// A player's hands for the phrases that are only notes (1.16, dev/LEDGER-116.md). 1,110 of the 1,800 phrases were written for any sound: a start, a length, a step of the
// scale, a loudness. A synth plays them as they stand. A bass or a guitar that did the same sounded like a sequencer, bar for bar the same, so on their strings a phrase
// goes through here first. What it does is what a bass player or a guitarist does with a part someone hands them on paper: keeps its harmony and its rhythm, answers it,
// lets a note go, walks back to the top, leans on some notes and only touches others.
// Everything comes from the seed, the phrase and the bar, so a song plays the same way every time; each group of four bars has a plan of its own.
#pragma once
// (included by Chops.h, inside namespace engine, after ChopNote and the scales)

struct ChopFeel { float loose, ghosts, late; }; // how many ms a stroke strays, dead notes a bar, and how far behind the beat the off-beats sit (ms)
// A style as a player hears it: m a machine's music, straight and tight; h heavy; g a groove; j jazz; l lo-fi, behind the beat; s slow.
inline char chopStyle(int genre, int sub) {
    static const char* const kind[8] = {"mmmmmm", "gmmmgggmgg", "gmmlgmmg", "gjjgjj", "hggh", "gggg", "mmmssg", "gjghhggllsm"};
    const char* k = kind[std::clamp(genre, 0, 7)]; while (sub-- > 0 && k[1]) ++k; return *k;
}
inline char chopStyle(const ChopInfo& c) { return chopStyle(c.genre, c.sub); }
inline ChopFeel chopFeel(int genre, int sub) { // machine music is tight, a groove breathes, jazz walks, slow songs drift
    switch (chopStyle(genre, sub)) { case 'm': return {12, .35f, 3}; case 'j': return {22, .5f, 4}; case 'l': return {24, .7f, 15}; case 's': return {22, .2f, 7}; default: return {20, .8f, 7}; }
}
// Does a player have a bass phrase on a sound without strings (1.16), and how much of one? The owner, 2026-12-23: synth basses "need less of this and some synth bass line should and can be robotic in nature", and "many synth lines, especially
// for more straightforward genres like trance, can ignore humanization". So a machine's music plays exactly as written up to the middle of the Variance knob and only then loosens, and a groove gets half of what a bass guitar would.
inline float chopKeysVary(const ChopSettings& s, float vary) {
    const ChopInfo& c = kChops[std::clamp((int)s.chop, 0, kNumChops - 1)]; if (c.role != 0 || (!s.player && vary == .5f)) return 0;
    const float much = chopStyle(c) == 'm' ? vary - .5f : .5f * vary; return much > .005f ? much : 0;
}
inline bool chopOnKeys(const ChopSettings& s, float vary) { return chopKeysVary(s, vary) > 0; }

// The plan of four bars and the Variance knob: under its middle more and more bars stay as written, over it the first of the four gets a change as well.
inline int chopPlan(int g, uint32_t seed, int index, long bar, float vary) {
    if (vary == .5f) return g; ChopDice v{chopHash(seed, (uint32_t)index, (uint32_t)bar, 907)}; v.next(); if (vary < .5f) return v.next() < 2 * vary ? g : 0;
    return g == 0 && v.next() < 1.8f * (vary - .5f) ? 1 + v.below(2) : g;
}
// How far a player's time wanders with it, against the middle of the knob: at the top half as much again, because even then it is a professional's.
inline float chopWander(float vary) { return vary < .5f ? 2 * vary : .5f + vary; }
// A bass line from a bass phrase. `home` is the key of the phrase's root on this neck, `lo` and `top` the neck's ends. Works on the grid, in ticks: the swing comes after.
// The plan of four bars: as written; an answer an octave up; a breath and a push; a walk back to the top. A bar that already moves (a walking line, a melody) keeps its
// notes and only leads into what follows. Returns the count.
inline int chopBassLine(ChopNote* out, int n, int most, int bars, long pass, const ChopInfo& info, uint32_t seed, int index, int home, int lo, int top, int scale, bool walks, float vary = .5f, bool keys = false) {
    const ChopFeel feel = chopFeel(info.genre, info.sub); auto key = [&](int deg, int alt = 0) { return home + chopSemis(deg, scale, alt); };
    std::sort(out, out + n, [](const ChopNote& a, const ChopNote& b) { return a.at < b.at; });
    auto put = [&](float at, float len, int deg, int alt, float vel, int how) { if (n < most) { ChopNote x{at, len, (int8_t)std::clamp(deg, -24, 39), (int8_t)std::clamp(alt, -1, 2), std::clamp(vel, 1 / 16.f, 1.f)}; x.how = (uint8_t)how; out[n++] = x; } };
    for (int b = 0; b < bars; ++b) {
        const long bar = pass * bars + b; const int g = chopPlan((int)(bar & 3), seed, index, bar, vary); ChopDice d{chopHash(seed, (uint32_t)index, (uint32_t)(bar >> 2), 211 + (uint32_t)g)}; d.next(); const float b0 = b * 48.f;
        int at[64], m = 0; for (int i = 0; i < n && m < 64; ++i) if (out[i].at >= b0 - .01f && out[i].at < b0 + 47.99f && chopKind(out[i]) != kPlayChk) at[m++] = i;
        if (!m) continue;
        int next = -1; for (int i = 0; i < n; ++i) if (out[i].at >= b0 + 47.99f && (next < 0 || out[i].at < out[next].at)) next = i;
        const int goal = next >= 0 ? out[next].deg : out[0].deg; // what the next bar, or the next time round, starts with
        int seen[7] = {}, kinds = 0, lowest = 99, highest = -99; for (int k = 0; k < m; ++k) { const int q = ((out[at[k]].deg % 7) + 7) % 7; kinds += !seen[q]++; lowest = std::min(lowest, (int)out[at[k]].deg); highest = std::max(highest, (int)out[at[k]].deg); }
        const bool still = kinds <= 2, octaves = highest - lowest >= 7; const bool dense = m >= 8;
        if (still && g == 1) { // the answer, in the second half of the bar: an octave up, or on a line that jumps octaves already the fifth
            const int first = dense ? m / 2 - 1 : m - 1 - (int)(m > 3 && d.next() < .5f), second = dense ? m - 2 : -1;
            for (int k : {first, second}) if (k > 0 && k < m) { ChopNote& x = out[at[k]]; const int up = octaves ? (x.deg - lowest >= 7 ? -3 : 4) : 7; if (key(x.deg + up) <= top - 5 && key(x.deg + up) >= lo) x.deg = (int8_t)(x.deg + up); else if (key(x.deg + 4) <= top) x.deg = (int8_t)(x.deg + 4); x.vel = std::min(1.f, x.vel + .08f); }
        } else if (((g == 2 && (still || dense)) || (g == 0 && dense && (bar >> 2 & 1))) && m >= 5) { // a breath: one weak note is only touched
            const int k = 1 + (int)(d.next() * (m - 2)); ChopNote& x = out[at[k]]; x.how = kPlayChk; x.vel = .36f; x.len = 1.5f;
        } else if (still && g == 3 && walks) { // the way back: the last strokes of the bar step down or up into what comes next
            int k0 = m; while (k0 > 1 && m - k0 < 4 && out[at[k0 - 1]].at >= b0 + (dense ? 32.5f : 23.5f)) --k0;
            if (m - k0 < 3) for (float t : {30.f, 36.f, 42.f}) { bool free = t > out[at[0]].at + 2; for (int k = 0; k < m; ++k) free &= std::fabs(out[at[k]].at - t) > 2.5f; if (free && m < 63) { put(t, 5, goal, 0, .74f, 0); at[m++] = n - 1; } } // a line with few notes gets quarter and eighth steps to walk on
            std::sort(at, at + m, [&](int a, int c) { return out[a].at < out[c].at; }); k0 = m; while (k0 > 1 && m - k0 < 4 && out[at[k0 - 1]].at >= b0 + (dense ? 32.5f : 23.5f)) --k0;
            const int steps = m - k0; static const int8_t way[4][4] = {{-4, -3, -2, -1}, {4, 3, 2, 1}, {7, 4, 2, 1}, {-3, -2, -1, -1}}; int w = (int)(d.next() * 4) & 3; if ((w == 0 || w == 3) && key(goal - (w == 0 ? 4 : 3)) < lo) w = d.next() < .5f ? 1 : 2; if (key(goal + way[w][4 - std::max(steps, 1)]) > top) w = key(goal - 4) >= lo ? 0 : 1;
            for (int k = 0; k < steps; ++k) { ChopNote& x = out[at[k0 + k]]; const int s = 4 - steps + k; x.deg = (int8_t)(goal + way[w][s]); x.alt = (int8_t)(w == 3 && s == 3 && chopSemis(goal, scale, 0) - chopSemis(goal - 1, scale, 0) == 2 ? 1 : 0); x.vel = std::clamp(.7f + .06f * k, .5f, .95f); x.len = std::max(x.len, 2.f); }
            for (int k = 0; k + 1 < m; ++k) if (out[at[k]].at + out[at[k]].len > out[at[k + 1]].at) out[at[k]].len = out[at[k + 1]].at - out[at[k]].at;
        } else if (!still && g == 3 && out[at[m - 1]].at >= b0 + 35.5f && std::abs(out[at[m - 1]].deg - goal) > 1 && std::abs(out[at[m - 1]].deg - goal) < 7) { // a line that moves: its last note leans on the first of the next bar, a step or a half step away
            ChopNote& x = out[at[m - 1]]; const int side = x.deg < goal && key(goal - 1) >= lo ? -1 : 1; x.deg = (int8_t)(goal + side); x.alt = (int8_t)(side < 0 && chopSemis(goal, scale, 0) - chopSemis(goal - 1, scale, 0) == 2 && d.next() < .5f ? 1 : 0); }
        if (g == 2 && !dense) { // a push into the next bar: a short note a step away from its first, after a last note that makes room for it
            int z = 0; for (int k = 1; k < m; ++k) if (out[at[k]].at > out[at[z]].at) z = k; ChopNote& x = out[at[z]]; const float t = x.at <= b0 + 40 ? b0 + (info.swing >= 40 ? 42 : 45) : x.at + 3; const bool under = key(goal - 1) >= lo;
            if (t < b0 + 46.5f && t - x.at > 2.5f && chopKind(x) != kPlayChk) { x.len = std::min(x.len, t - x.at - .4f); put(t, 2.5f, m <= 5 && x.at > b0 + 40 ? x.deg : under ? goal - 1 : goal + 1, 0, .62f, 0); } }
        // dead notes: the hand touches the string where the line is silent, mostly just before a note that matters
        float want = feel.ghosts * (g == 0 ? .6f : 1.f) * std::min(2 * vary, 1.4f); for (int tries = 0; tries < 12 && want > 0; ++tries) { if (d.next() > want && want < 1) break; want -= 1;
            const bool triplets = info.swing >= 40 && m <= 5; const float t = b0 + (triplets ? 6.f + 12 * (float)d.below(4) : 3.f * (float)(1 + d.below(15))); bool free = t < b0 + 47; float before = b0 - 48; for (int i = 0; i < n; ++i) { free &= std::fabs(out[i].at - t) > 2.5f; if (out[i].at < t && out[i].at > before) before = out[i].at; }
            if (!free || (keys && !triplets && std::fmod(t - b0, 12.f) < .1f)) continue; /* a synth bass leaves the beat to the drum */ int from = -1; for (int i = 0; i < n; ++i) if (out[i].at == before) from = i; if (from >= 0 && out[from].at + out[from].len > t) { if (out[from].len > 14) continue; out[from].len = std::max(1.5f, t - out[from].at - .5f); } // a long note is not cut for it
            put(t, 1.5f, from >= 0 ? out[from].deg : goal, 0, .3f + .08f * d.next(), kPlayChk); }
    }
    // the weight of every stroke, from where it stands in the beat, the bar and the phrase, and how it leans in time
    static const float weigh[4] = {1, .7f, .93f, .78f}, beatW[4] = {1.04f, .9f, 1, .94f};
    for (int i = 0; i < n; ++i) { ChopNote& x = out[i]; if (chopKind(x) == kPlayChk) { x.push = -3; continue; }
        const int q = (int)std::lround(x.at / 3) & 3, bar = (int)(x.at / 48), beat = ((int)(x.at / 12) + (int)((pass * bars + bar) & 2)) & 3; /* the weight moves on every second bar */ const float was = x.vel; x.vel = std::clamp(x.vel < .02f ? .02f : weigh[q] * beatW[beat] * (x.vel >= .84f ? 1.02f : x.vel < .6f ? .82f : .93f) * .95f, .3f, 1.f); if (keys && vary < .5f) x.vel = was + (x.vel - was) * 2 * vary; x.push = (int8_t)std::lround(q == 0 ? -1.f : q == 2 ? feel.late * .5f : feel.late); }
    return n;
}

// What no two bars, and no two times round, have in common: a stroke lands a little early or late, a little louder or softer, and is held a little longer or shorter. After the swing.
inline void chopBassFeel(ChopNote* out, int n, int bars, long pass, const ChopInfo& info, uint32_t seed, int index, float human, float vary = .5f) {
    const ChopFeel feel = chopFeel(info.genre, info.sub); ChopDice d{chopHash(seed, (uint32_t)index, (uint32_t)pass, 233)}; d.next(); const float tick = info.bpm / 5000.f, wide = 2 * vary, h0 = .35f + 1.5f * human, h = h0 * wide; // ms to ticks
    float drift = 0; int bar = 0;
    for (int i = 0; i < n; ++i) { ChopNote& x = out[i]; while (bar < bars && x.at >= bar * 48.f) { drift = std::clamp(drift + (d.next() - .5f) * feel.loose, -feel.loose * .6f, feel.loose * .6f); ++bar; }
        const float gap = i + 1 < n ? out[i + 1].at - x.at : bars * 48.f - x.at, was = x.at; const bool ghost = chopKind(x) == kPlayChk;
        x.vel = std::clamp(x.vel * (1 + (d.next() + d.next() - 1) * .2f * h), .12f, 1.f);
        if (x.at > .5f) x.at = std::max(.5f, x.at + (x.push + (drift + (d.next() + d.next() - 1) * feel.loose) * chopWander(vary)) * h0 * tick);
        if (ghost) continue; const float held = x.len >= gap - 1.2f ? gap * (.95f + .1f * (d.next() - .5f) * std::min(wide, 1.3f)) : std::min(x.len * (1.22f + .34f * (d.next() - .5f) * wide), std::max(x.len, gap * .94f)); x.len = std::max(.8f, std::min(held, gap - (x.at - was) - .1f)); } // recorded players let a bass note sound for nine tenths of the way to the next (the owner, 2026-12-23: "all notes just a smidge more sustain or decay to make it more human like")
}

// The same line on a synth sound (the owner on the phrase Eclipse Bass, 2026-12-23: "needs more variance and maybe all notes just a smidge more sustain or decay to make it more human like"). There is no string to deaden or to
// brighten, so the hand is heard in how hard, how early and how long each key goes down: every note is held a little longer than written and no two alike, a dead note becomes a light touch, a written slide stays one, and no
// note runs into the next by accident. `reach` says how bright the touch is, in 64ths of an octave of the filter: a harder stroke is a brighter one, which is still heard where a sound's own compressor irons the level flat.
inline void chopBassKeys(ChopNote* out, int n, int bars, long pass, const ChopInfo& info, uint32_t seed, int index, float vary) {
    const float loose = std::min(chopFeel(info.genre, info.sub).loose, 16.f); /* it sits with a drum machine */ ChopDice d{chopHash(seed, (uint32_t)index, (uint32_t)pass, 239)}; d.next(); auto dice = [&] { return d.next() + d.next() - 1; };
    const float tick = info.bpm / 5000.f, wide = 2 * vary, some = std::min(1.f, wide), end = bars * 48.f; float drift = 0; int bar = 0; // ms to ticks
    auto until = [&](int i) { return (i + 1 < n ? out[i + 1].at : end + out[0].at) - out[i].at; }; // the next note, or the first of the next time round
    for (int i = 0; i < n; ++i) { ChopNote& x = out[i]; while (bar < bars && x.at >= bar * 48.f) { drift = std::clamp(drift + (d.next() - .5f) * loose, -loose * .6f, loose * .6f); ++bar; }
        const float gap = until(i); const bool slides = x.len > gap + .5f;
        x.vel = std::clamp(x.vel * (1 + dice() * .24f * wide), .12f, 1.f); x.reach = (int8_t)std::clamp((int)std::lround((.6f * dice() + 1.6f * (x.vel - .75f)) * 64 * wide), -127, 127); x.endBy = slides;
        if (chopKind(x) == kPlayChk) x.how = 0; else if (x.len >= gap * .9f) x.len = gap * (1 - some * (.04f - .05f * dice())); else x.len = std::min(x.len * (1 + some * (.2f + .16f * dice())), std::max(x.len, gap * .95f));
        if (x.at > .5f) x.at = std::max(.5f, x.at + (x.push * some + (drift + dice() * loose) * chopWander(vary)) * .875f * tick); }
    for (int i = 0; i < n; ++i) { ChopNote& x = out[i]; const float gap = std::max(.8f, until(i)); x.len = x.endBy ? gap + 1 : std::clamp(x.len, .8f, gap); } // endBy: a slide, until buildChopPass has every note in its place
}

// ---- Licks (1.16): what tools/licks_116.txt says a guitarist plays, string by string. The writing has the notes, the strokes, the accents and how far a stroke leans;
// here are the key, the instrument, and what no two times round have in common.

// The key: a capo up to seven frets, or the whole instrument tuned down by up to four semitones, so that the open strings stay open. A riff of chords through a driven
// amp (`low`, 1.17) goes up by four at most and down by seven: with a capo at the fifth fret a riff in A was thin, and a guitar for such music has its lowest string there.
inline int chopLickShift(const ChopInfo& info, int rootPc, bool low = false) { int k = ((rootPc - info.root) % 12 + 12) % 12; const int up = info.inst == kLickBass ? 9 : low && info.role == 1 ? 4 : 7; return k > up ? k - 12 : k; }
// The same step of another scale: how far a note moves. One between two steps (a blue note, a slide from below) stays where it is.
inline int chopTurned(int semis, int from, int to) { if (from == to) return 0; const int q = ((semis % 12) + 12) % 12; for (int d = 0; d < 7; ++d) if (kChopSteps[from][d] == q) return kChopSteps[to][d] - q; return 0; }
// A held chord as bits, one for each semitone over its lowest note, seen from the note `up` semitones higher; and where its root is when it is held upside down: 0 unless another of its notes has both its third and its fifth.
inline uint32_t chopFrom12(uint32_t held, int up) { return ((held >> up) | (held << (12 - up))) & 0xFFF; }
inline int chopChordRoot(uint32_t held) { for (int up = 0; up < 12; ++up) if (held >> up & 1) { const uint32_t h = chopFrom12(held, up); if ((h >> 7 & 1) && (h & 0x18)) return up; } return 0; }
inline bool chopLickOwn(const ChopInfo& info, const ChopNeck& neck) { return info.inst == kLickGuitar ? neck.six != 0 : info.inst == kLickBass ? neck.bass != 0 : neck.strings == kLickStrings[info.inst] && !neck.six && !neck.bass && (neck.std[0] - kLickOpen[info.inst][0]) % 12 == 0; } // the instrument it was written for
// A lick's notes as they fit what you hold. A chosen scale, or a held chord of the other kind: a lick in a minor key plays in Mixolydian over a major chord, one in a major key in Dorian over a minor one, and one in the Spanish scale (Phrygian under a
// major chord) only changes its third. And the rest of the chord: a fourth or a second in place of the third, a fifth that is flat or sharp, its seventh or its sixth.
struct ChopFit {
    const ChopInfo& info; const int minor; bool other, whole, sevens = false; int to, third, fifth, seventh, deep = 999, high = -1;
    ChopFit(const ChopNote* out, int n, const ChopSettings& s, const ChopInfo& i, int m, uint32_t held) : info(i), minor(m) {
        other = s.scale == 0 && minor >= 0 && (minor == 0) != (info.major != 0); to = s.scale > 0 ? s.scale - 1 : other && info.scale != 3 ? minor == 1 ? 2 : 4 : info.scale;
        auto has = [&](int q) { return held >> q & 1; }; whole = s.scale == 0 && (held & (held - 1)); third = has(3) || has(4) ? -1 : has(5) ? 5 : has(2) ? 2 : -1; fifth = has(7) ? -1 : has(6) ? 6 : has(8) ? 8 : -1; seventh = has(10) ? 10 : has(11) ? 11 : has(9) ? 9 : -1;
        if (whole && seventh > 0) for (int k = 0; k < n; ++k) if (chopKind(out[k]) != kPlayChk) { const int key = chopLickKey(info, out[k]), q = ((key - info.root) % 12 + 12) % 12; sevens |= q == 10 || q == 11; if (q == 0) { deep = std::min(deep, key); high = std::max(high, key); } } // a part without a seventh gives it to its highest root
    }
    int operator()(int key) const { const int q = ((key - info.root) % 12 + 12) % 12;
        if (whole) { if (q == (info.major ? 4 : 3) && third > 0) return key + third - q; if (q == 7 && fifth > 0) return key + fifth - q; if ((q == 10 || q == 11) && seventh > 0) return key + seventh - q; if (q == 0 && seventh > 0 && !sevens && info.role != 2 && key == high && high > deep) return key + seventh - 12; }
        if (other && minor == 1 && q == 4) return key - 1; return key + chopTurned(q, info.scale, to); }
};
inline int chopLickOnNeck(ChopNote* out, int n, const ChopSettings& s, const ChopInfo& info, int minor, uint32_t held, const ChopNeck& neck) {
    const ChopFit turned(out, n, s, info, minor, held);
    const bool own = chopLickOwn(info, neck);
    const int lo = neck.lo(), top = neck.top(), up = own ? neck.std[0] - kLickOpen[info.inst][0] : 0; int best = 0, wrong[9] = {};
    for (int i = 0; i < n; ++i) { out[i].key = (int16_t)(turned(chopLickKey(info, out[i])) + out[i].alt + up); for (int k = -4; k <= 4; ++k) wrong[k + 4] += out[i].key + 12 * (k + s.octave) < lo || out[i].key + 12 * (k + s.octave) > top; }
    if (!own) for (int d = 0; d <= 4; ++d) for (int k : {-d, d}) if (wrong[k + 4] < wrong[best + 4]) best = k; // another instrument: whole octaves that leave the fewest notes off its strings, the nearest first
    static thread_local bool placed[kChopMost]; int m = 0; const int under = neck.low && info.role == 1 ? -7 : -4; // how far the strings can be tuned down, see chopLickShift
    for (int i = 0; i < n; ++i) { ChopNote& x = out[i]; const int key = x.key + 12 * (best + s.octave), str = x.str - 1; x.key = (int16_t)key;
        placed[i] = own && s.octave == 0 && (chopKind(x) == kPlayHarmonic || str >= neck.strings || (key - neck.open[str] >= under && key - neck.open[str] <= neck.frets)); } // as written: its string, its fret, open strings and all
    for (int i = 0; i < n; ++i) if (!placed[i]) { ChopNote& x = out[i]; const bool harm = chopKind(x) == kPlayHarmonic; const int key = harm && x.key <= top + 12 && x.key >= lo ? x.key : neck.inside(x.key);
        int taken = 0; for (int j = 0; j < n; ++j) if (placed[j] && std::fabs(out[j].at - x.at) < .02f && out[j].str) taken |= 1 << (out[j].str - 1); // another string, one that nothing else in the stroke needs
        const int t = neck.stringFor(key, taken); x.key = (int16_t)key; if (t < 0) x.str = 0; else { x.str = (uint8_t)(t + 1); placed[i] = true; } }
    for (int i = 0; i < n; ++i) if (out[i].str) out[m++] = out[i]; // more notes than strings: the last ones stay out
    return m;
}
// Where each stroke lands, how hard, and when the string stops. In ticks, after the swing. `fingers`: plucked, not picked, so a chord's strings leave the hand one after the other. Returns the count.
inline int chopLickFeel(ChopNote* out, int n, int bars, long pass, const ChopInfo& info, uint32_t seed, int index, float human, bool fingers, float vary = .5f) {
    ChopDice d{chopHash(seed, (uint32_t)index, (uint32_t)pass, 307)}; d.next(); const float tick = info.bpm / 5000.f, wide = 2 * vary, time = chopWander(vary), h0 = .35f + 1.5f * human, h = h0 * wide, loose = info.loose; auto dice = [&] { return d.next() + d.next() - 1; }; // ms to ticks; how far a stroke strays
    { // no hand takes all the strings of a chord every time: a stroke back up leaves out a low one or two, a light one down stops short of the highest, unless that is where the tune is
        ChopDice e{chopHash(seed, (uint32_t)index, (uint32_t)pass, 311)}; e.next(); int k = 0, top0 = -1; for (int i = 0; i < n;) { int j = i, many = 0, high = 0, low = 0; for (; j < n && out[j].at == out[i].at; ++j) if (chopStrummed(out[j]) && chopKind(out[j]) != kPlayChk) { if (!many++) low = j; high = j; }
            const ChopNote x = out[i]; int skip0 = 0, skip1 = 0; const float roll = e.next(), more = e.next(); if (many >= 4 && !(x.how >> 3 & 3)) { const bool weak = std::fabs(std::fmod(x.at + .05f, 24.f)) > .1f || x.vel < .7f; const int top = out[high].deg + 32 * out[high].str; if (weak && roll < .4f * wide) { if (chopKind(out[high]) == kPlayDown && top == top0 && more < .6f) skip1 = 1; else skip0 = 1 + (many > 4 && more < .35f * wide); } top0 = top; }
            for (int q = i; q < j; ++q) if (!(q >= low && q < low + skip0 && many) && !(skip1 && q == high)) out[k++] = out[q]; i = j; }
        n = k; }
    static thread_local float was[kChopMost]; float drift = 0, stroke = 0, weight = 1, arc = 1, finger = 0, last = -99; int bar = 0, below = 0;
    for (int i = 0; i < n; ++i) { ChopNote& x = out[i]; was[i] = x.at;
        if (x.at != last) { const bool rides = x.at - last < 75 * tick; last = x.at; finger = 0; while (bar < bars && x.at >= bar * 48.f) { drift = std::clamp(drift + (d.next() - .5f) * loose, -loose * .5f, loose * .5f); arc = 1 + dice() * .1f * wide; ++bar; } // no two bars at one loudness
            if (!rides) { stroke = x.push + (drift + dice() * loose) * h0 * time; weight = arc * (1 + dice() * .18f * h); } } // what comes that close after a stroke belongs to it: a hammer-on into a note, a rake
        else if (fingers && !chopStrummed(x)) finger += 2 + 6 * d.next(); // thumb first, then the fingers
        else if (!chopStrummed(x)) finger += (x.how >> 6 & 1 ? -1.f : 1.f) * (x.str - below == 1 ? 5 + 7 * d.next() : 4 * d.next()); // a double stop: the pick goes through one string, then the next; strings further apart take the pick and a finger
        below = x.str;
        x.vel = std::clamp(x.vel * weight * (1 + (d.next() - .5f) * .12f * h), .08f, 1.f);
        if (x.at > .5f) x.at = std::max(.5f, x.at + (stroke + finger * h0) * tick); else x.at += finger * h0 * tick; }
    for (int i = 0; i < n; ++i) { ChopNote& x = out[i]; if (chopKind(x) == kPlayChk) continue; int j = -1; for (int k = 0; k < n; ++k) if (out[k].str == x.str && was[k] > was[i] + .01f && (j < 0 || was[k] < was[j])) j = k; // the next on this string
        const float end = was[i] + x.len, gap = j >= 0 ? out[j].at - x.at : 1e9f;
        if (j >= 0 && end >= was[j] - .3f) { const int k = chopKind(out[j]); x.endBy = 1;
            if (k == kPlayHammer || k == kPlaySlide) { x.len = gap + 1; x.endBy = 0; } // the hand takes over a string that still rings
            else x.len = gap - (k == kPlayChk ? 0 : chopStrummed(x) ? out[j].deg == x.deg ? 4 + 8 * (d.next() - .5f) * wide : 32 + 35 * (d.next() - .5f) * wide : 20 + 24 * (d.next() - .5f) * std::min(wide, 1.6f)) * h0 * tick; } // the finger lands on it, or the hand lifts for the next chord
        else { if (info.inst == kLickBass) { float room = bars * 48.f + was[0] - was[i]; for (int k = 0; k < n; ++k) if (was[k] > was[i] + .01f) room = std::min(room, was[k] - was[i]); x.len = std::max(x.len, std::min(1.22f * x.len, .94f * room)); } // a bass note sounds a little longer than it is written, up to the next one
            x.len = std::min(x.len + dice() * 22 * h * tick, gap - .1f); x.endBy = 2; }
        x.len = std::max(.4f, x.len); }
    return n;
}

// The fretting hand is in one place at a time (1.16): a stroke on far frets ends what it was holding until then, on whichever strings. `reach`: how far the lick itself makes it stretch, 5 frets at least.
inline bool chopPressed(const ChopNote& x) { return x.deg > 0 && chopKind(x) != kPlayHarmonic && chopKind(x) != kPlayChk; }
template <class F> void chopGrips(ChopNote* out, int n, float together, F&& each) { // sorted by time; each(first note of the stroke, the one after its last, lowest and highest fret of the stroke, and of everything still held)
    for (int i = 0; i < n;) { int j = i, a = 99, b = 0; for (; j < n && out[j].at < out[i].at + together; ++j) if (chopPressed(out[j])) { a = std::min(a, (int)out[j].deg); b = std::max(b, (int)out[j].deg); }
        int lo = a, hi = b; if (b) for (int k = 0; k < i; ++k) if (chopPressed(out[k]) && out[k].at + out[k].len > out[i].at + .1f * together) { lo = std::min(lo, (int)out[k].deg); hi = std::max(hi, (int)out[k].deg); } if (b) each(i, a, b, lo, hi); i = j; }
}
inline int chopReach(ChopNote* out, int n) { int reach = 5; chopGrips(out, n, .5f, [&](int, int, int, int lo, int hi) { reach = std::max(reach, hi - lo); }); return reach; }
inline void chopOneHand(ChopNote* out, int n, int reach, float together) {
    chopGrips(out, n, together, [&](int i, int a, int b, int lo, int hi) { if (hi - lo > reach) for (int k = 0; k < i; ++k) { ChopNote& x = out[k]; if (chopPressed(x) && x.at + x.len > out[i].at && (x.deg < b - reach || x.deg > a + reach)) x.len = std::max(.03f, out[i].at - x.at); } });
}

// Where along the strings the picking hand is, and how fast it crosses them (1.16). It wanders from bar to bar, digs in nearer the bridge for an accent, rests nearer the neck for a soft stroke, and
// tears through the strings when it means it. On the finished pass, in beats: `u` is a beat as written.
inline void chopTouch(ChopNote* out, int n, float u, long pass, const ChopInfo& info, uint32_t seed, int index, float vary) {
    ChopDice d{chopHash(seed, (uint32_t)index, (uint32_t)pass, 1009)}; d.next(); auto dice = [&] { return d.next() + d.next() - 1; }; const float wide = 2 * vary, near2 = 75 * info.bpm / 60000.f * u; float place = 0, reach = 0, quick = 0, last = -99, at = -99; int bar = -1;
    for (int i = 0; i < n; ++i) { ChopNote& x = out[i]; const int b = (int)((x.at + .06f * u) / (4 * u)); while (bar < b) { place = std::clamp(.6f * place + dice() * .32f * wide, -.45f, .45f); ++bar; }
        if (x.at - at > .02f * u) { if (x.at - last > near2) { reach = place + dice() * .14f * wide - .45f * (x.vel - .68f) * std::min(1.f, wide); quick = 1.1f * (x.vel - .68f) + dice() * .4f * wide; last = x.at; } at = x.at; }
        x.reach = (int8_t)std::lround(64 * std::clamp(reach, -.9f, .9f)); x.quick = (int8_t)std::lround(32 * std::clamp(quick, -1.2f, 1.2f)); }
}
