// What a player does with a lick when it comes round again (1.16, dev/LEDGER-116.md). The first time it is as written, but for the bars that repeat one before them; after that nobody who plays for a living plays it quite the same:
// a chug becomes two, a weak stroke is let go, a note gets a hammer-on from the fret below, two steps lead back to the top. The Variance knob says how many of these a bar gets, the style which
// ones it likes, and the bar itself which ones fit. Bends, vibrato and slides are only ever where the lick has them written.
// Everything comes from the seed, the lick, the time round and the bar, so a song plays the same way every time.
#pragma once
// (included by Chops.h, inside namespace engine, after ChopHands.h)

enum { kTurnDouble, kTurnDrop, kTurnGrace, kTurnPair, kTurnScratch, kTurnEarly, kTurnStop, kTurnWalk, kTurnLean, kTurnLift, kTurnThumb, kTurnRake, kTurnMordent, kTurnSlur, kTurnPush, kTurnLate, kTurnOther, kTurnOctave, kTurns };
// How readily each of the eleven styles does it, 0 to 9: a stroke in two, a weak stroke let go, a hammer-on into a note, a second string along with it, strokes over damped strings, a chord that comes
// early, a stop, a walk to the top, an accent moved, the palm lifted, the thumb along with a treble string, a rake over dead strings, a quick turn, a hammer-on in place of a stroke, a note that
// comes early, one that hangs back, another string of the same grip, a bass note's octave
inline const char* const kTurnLikes[11] = {"242232124002044225", "216422341216333422", "422322342603133223", "420244346501013123", "611000463900241012", "136220072030152252", "332031342030025243", "030030223000012311", "035222222030233442", "333232133230024253", "320031304220012144"};
inline const int8_t kTurnMost[kTurns] = {9, 9, 3, 2, 3, 2, 1, 2, 9, 3, 3, 1, 1, 4, 3, 2, 6, 3}; // in one time round, up to the middle of the knob

struct ChopTurns {
    ChopNote* out; int n; const int most; const ChopInfo& info; const float end, bar, ms; // the pass and a bar in ticks, and a millisecond
    struct Hit { float at, stop, vel; int from, to; bool strum, dead, palm, tied, harm; };
    Hit* hit; int m = 0, strings; uint32_t palette = 0; bool six = false; ChopDice d{1};

    ChopTurns(ChopNote* o, int count, int room, const ChopInfo& i, float length) : out(o), n(count), most(room - 8), info(i), end(length), bar(12.f * chopMeter(i)), ms(i.bpm / 5000.f), strings(kLickStrings[i.inst]) {
        static thread_local Hit store[kChopMost + 1]; hit = store; int seen[12] = {}, all = 0;
        for (int k = 0; k < 7; ++k) palette |= 1u << kChopSteps[info.scale][k];
        for (int k = 0; k < n; ++k) if (chopKind(out[k]) != kPlayChk) { ++seen[over(chopLickKey(info, out[k]))]; ++all; } // a blue note or a borrowed one that the lick keeps coming back to belongs to it
        for (int q = 0; q < 12; ++q) if (seen[q] * 12 > all) palette |= 1u << q;
        gather(); for (int k = 0; k < m; ++k) six |= std::fmod(hit[k].at + .05f, 6.f) > 2.5f && std::fmod(hit[k].at + .05f, 6.f) < 3.5f;
    }
    int over(int key) const { return ((key - info.root) % 12 + 12) % 12; }
    bool fits(int key) const { return palette >> over(key) & 1; }
    int open(int str) const { return kLickOpen[info.inst][std::clamp(str - 1, 0, 5)]; }
    static bool onBeat(float at) { const float q = at / 12; return std::fabs(q - std::round(q)) < .06f; }
    // the strokes: what starts at the same time
    void gather() {
        std::stable_sort(out, out + n, [](const ChopNote& a, const ChopNote& b) { return a.at != b.at ? a.at < b.at : a.str < b.str; }); m = 0;
        for (int i = 0; i < n;) { int j = i; Hit h{out[i].at, 0, 0, i, i, false, true, true, false, false};
            for (; j < n && out[j].at < out[i].at + .05f; ++j) { const ChopNote& x = out[j]; const int k = chopKind(x); h.stop = std::max(h.stop, x.at + x.len); h.vel = std::max(h.vel, x.vel); h.strum |= chopStrummed(x) && k != kPlayChk; h.dead &= k == kPlayChk; h.palm &= (x.how >> 3 & 3) > 0 && k != kPlayChk && k != kPlayBend; h.tied |= k == kPlayHammer || k == kPlaySlide || k == kPlayBend || (k == kPlayPick && (x.how >> 5 & 1)); h.harm |= k == kPlayHarmonic || chopScrapes(x); }
            h.to = j; hit[m++] = h; i = j; }
    }
    float next(int i) const { return i + 1 < m ? hit[i + 1].at : end; }
    float gap(int i) const { return next(i) - hit[i].at; }
    bool one(int i) const { return hit[i].to - hit[i].from == 1 && !hit[i].strum && !hit[i].dead && !hit[i].harm; }
    bool joins(int i) const { return i + 1 < m && hit[i + 1].tied; } // the next stroke grows out of this one
    bool still(int i) const { return !hit[i].tied && !hit[i].harm && !joins(i); } // nothing hangs on it
    ChopNote& note(int i) { return out[hit[i].from]; }
    void put(const ChopNote& x) { if (n < most) out[n++] = x; }
    void lift(float from, float to) { int k = 0; for (int i = 0; i < n; ++i) if (out[i].at < from - .05f || out[i].at >= to - .05f) out[k++] = out[i]; n = k; }
    void quiet(float at) { for (int i = 0; i < n; ++i) if (out[i].at < at - .05f && out[i].at + out[i].len > at) out[i].len = std::max(.5f, at - out[i].at); } // what rings stops here
    template <class F> int pick(float from, float to, F&& good) { int got = -1, seen = 0; for (int i = 0; i < m; ++i) if (hit[i].at >= from - .05f && hit[i].at < to - .05f && good(i) && d.next() * ++seen < 1) got = i; return got; }
    static uint8_t as(uint8_t how, int kind) { return (uint8_t)((how & ~7) | kind); }

    // One change somewhere between two places in the pass. False: nothing here lends itself to it.
    bool turn(int what, float from, float to) {
        float loud = 0; for (int i = 0; i < m; ++i) if (hit[i].at >= from - .05f && hit[i].at < to - .05f) loud = std::max(loud, hit[i].vel);
        const float after = from + bar * std::ceil((to - from) / bar - .01f); // the bar line that follows
        switch (what) {
            case kTurnDouble: { // a chug, a low note or an open eighth in two: down, and back up
                auto split = [&](int k) { const float g = gap(k); for (float x : {3.f, 4.f, 6.f, 8.f, 12.f}) if (std::fabs(g - x) < .1f) return .5f * g; return std::fabs(g - 9) < .1f ? 6.f : 0.f; }; // on the beat's own grid
                const int i = pick(from, to, [&](int k) { const Hit& h = hit[k]; const float s = split(k); return !h.dead && still(k) && s > 0 && std::min(s, gap(k) - s) / ms > (h.strum && !h.palm ? 95 : 78) && (h.palm || h.strum || info.role < 2 || (info.role == 2 && gap(k) > 11.9f)); });
                if (i < 0) return false; const Hit h = hit[i]; const float half = split(i), rest = gap(i) - half; int top = 0; for (int k = h.from; k < h.to; ++k) top = std::max(top, (int)out[k].str); const bool rings = h.strum && !h.palm;
                for (int k = h.from; k < h.to; ++k) { ChopNote y = out[k]; const float was = y.len; out[k].len = std::min(was, half * .94f); if (rings && y.str < top - 3) continue; y.at += half; y.len = std::max(.5f, was > half ? was - half : std::min(was, rest * .9f)); y.vel *= rings ? .74f : .84f; y.how = chopStrummed(y) ? as(y.how, kPlayUp) : (uint8_t)(y.how ^ 2 << 5); put(y); }
                return true; }
            case kTurnDrop: { // a weak stroke let go: the one before it rings on, or there is a breath
                int many = 0; for (int i = 0; i < m; ++i) many += hit[i].at >= from - .05f && hit[i].at < to - .05f; if (many < 4) return false;
                const int i = pick(from, to, [&](int k) { return k > 0 && !onBeat(hit[k].at) && still(k) && hit[k].vel < .87f * loud; }); if (i < 0) return false;
                const Hit& b = hit[i - 1]; if (!b.dead && !b.palm) for (int k = b.from; k < b.to; ++k) if (out[k].at + out[k].len > hit[i].at - .6f) out[k].len = next(i) - out[k].at;
                const float at = hit[i].at; lift(at, at + .1f); return true; }
            case kTurnGrace: { // the finger comes down a moment after the pick: from the step below, on the beat
                int by = 0; const int i = pick(from, to, [&](int k) { if (!one(k) || k == 0 || !still(k) || chopKind(note(k)) != kPlayPick || (note(k).how >> 3 & 3) > 1 || note(k).deg < 1) return false; const ChopNote& x = note(k); return std::min(x.len, gap(k)) / ms > 150 && (x.at - hit[k - 1].at) / ms > 135 && (fits(chopLickKey(info, x) - 1) || (x.deg > 1 && fits(chopLickKey(info, x) - 2))); });
                if (i < 0) return false; ChopNote& x = note(i); const int key = chopLickKey(info, x); by = x.deg > 1 && fits(key - 2) && !(fits(key - 1) && d.next() < .5f) ? 2 : 1; const float g = (56 + 24 * d.next()) * ms;
                ChopNote y = x; y.at -= g; y.len = g; y.deg = (int8_t)(x.deg - by); y.vel *= .94f; x.how = as(x.how & 0x80, kPlayHammer); x.vel *= .92f; for (int k = 0; k < n; ++k) if (out[k].str == y.str && out[k].at < y.at && out[k].at + out[k].len > y.at) out[k].len = y.at - out[k].at; put(y); return true; }
            case kTurnPair: { // the string next to it, a third or a fourth higher, under the same hand
                if (info.inst == kLickBass) return false; auto mate = [&](const ChopNote& x) { const int s = x.str + 1; if (s > strings || (info.inst == kLickBanjo && s == 5)) return -1; int best = -1; for (int f = std::max(0, x.deg - 2); f <= x.deg + 2; ++f) { const int step = open(s) + f - chopLickKey(info, x); if (step < 3 || step > 5 || !fits(open(s) + f) || (f == 0 && x.deg > 3)) continue; if (best < 0 || (info.sub >= 1 && info.sub <= 4) == (step == 5)) best = f; } return best; };
                const int i = pick(from, to, [&](int k) { return one(k) && still(k) && chopKind(note(k)) == kPlayPick && (note(k).how >> 3 & 3) == 0 && note(k).str >= 3 - (strings == 4) && hit[k].vel > .75f * loud && std::min(note(k).len, gap(k)) / ms > 120 && mate(note(k)) >= 0; });
                if (i < 0) return false; ChopNote y = note(i); const int f = mate(y); y.deg = (int8_t)f; ++y.str; y.vel *= .88f; for (int k = 0; k < n; ++k) if (out[k].str == y.str && out[k].at < y.at && out[k].at + out[k].len > y.at) out[k].len = y.at - out[k].at; put(y); return true; }
            case kTurnScratch: { // the hand keeps moving where the chord is silent, and brushes the damped strings
                const float grid = six && 3 / ms > 86 ? 3 : 6; const int i = pick(from, to, [&](int k) { int s = 0; for (int q = hit[k].from; q < hit[k].to; ++q) s += chopStrummed(out[q]); return s >= 2 && !hit[k].harm && next(k) - hit[k].stop > 5.4f && (next(k) - hit[k].stop) / ms > 180; });
                if (i < 0) return false; const Hit h = hit[i]; const float stop = std::min(next(i), to); bool any = false;
                for (float t = std::ceil((h.stop + .4f) / grid) * grid; t < stop - .6f * grid; t += grid) { if (any ? d.next() < .35f : d.next() < .15f) continue; const bool up = std::lround(t / 3) & 1; any = true; for (int k = h.from; k < h.to; ++k) if (chopStrummed(out[k])) { ChopNote y = out[k]; y.at = t; y.len = 2; y.vel = std::clamp((up ? .46f : .56f) * h.vel, .12f, .6f); y.how = (uint8_t)(kPlayChk | 3 << 3 | 1 << 5); y.push = 0; put(y); } }
                return any; }
            case kTurnEarly: { // a chord on the beat comes before it, and rings into it
                const float lead = six && info.bpm < 126 ? 3 : 6; const int i = pick(from, to, [&](int k) { return k > 0 && hit[k].strum && still(k) && hit[k].to - hit[k].from > 1 && onBeat(hit[k].at) && hit[k].vel > .8f * loud && hit[k].at - hit[k - 1].at > lead + 2.9f; });
                if (i < 0) return false; const float at = hit[i].at - lead; quiet(at); for (int k = hit[i].from; k < hit[i].to; ++k) { out[k].at -= lead; out[k].len += lead; out[k].vel = std::min(1.f, out[k].vel * 1.05f); out[k].push = -2; } return true; }
            case kTurnStop: { // everything stops for the last beat
                const float t = after - 12; int in = 0, before = 0; for (int i = 0; i < m; ++i) { before += hit[i].at >= from - .05f && hit[i].at < t - .05f; if (hit[i].at < t - .05f || hit[i].at >= after - .05f) continue; ++in; if (!(hit[i].strum || hit[i].dead || hit[i].palm) || hit[i].tied || hit[i].harm) return false; }
                if (!in || before < 3) return false; lift(t, after); quiet(t); return true; }
            case kTurnWalk: { // two steps lead into the first note of what follows
                int top = -1; for (int i = 0; i < m && top < 0; ++i) if (std::fabs(hit[i].at - (after > end - .1f ? 0 : after)) < .1f) top = i; if (top < 0 || hit[top].dead || hit[top].harm) return false;
                const ChopNote goal = out[hit[top].from]; if (goal.str < 1) return false; const float step = 6 / ms < 265 ? 6 : 3, t = after - 2 * step; int in = 0, line = 0, palm = 0; for (int i = 0; i < m; ++i) if (hit[i].at >= t - .05f && hit[i].at < after - .05f) { ++in; if (hit[i].tied || hit[i].harm) return false; line += one(i); palm = std::max(palm, hit[i].palm ? out[hit[i].from].how >> 3 & 3 : 0); }
                if (line > 1 || (i0(t) >= 0 && hit[i0(t)].tied)) return false; const int key = chopLickKey(info, goal); int f[2]; const bool chromatic = d.next() < (info.sub >= 1 && info.sub <= 4 ? .3f : .12f);
                auto way = [&](int side) { int at = key, k = 0; while (k < 2) { at += side; if (std::abs(at - key) > 5) return false; if (chromatic || fits(at)) f[1 - k++] = at - open(goal.str); } return std::min(f[0], f[1]) >= 0 && std::max(f[0], f[1]) <= 15 && std::abs(f[0] - goal.deg) <= 4; };
                const int first = d.next() < .62f ? -1 : 1; if (!way(first) && !way(-first)) return false; lift(t, after); quiet(t);
                for (int k = 0; k < 2; ++k) { ChopNote y{t + k * step, step * .93f, (int8_t)f[k], 0, std::clamp(goal.vel * (.8f + .08f * k), .1f, 1.f)}; y.str = goal.str; y.how = (uint8_t)(kPlayPick | palm << 3 | (k && step < 4 ? 2 << 5 : 0)); put(y); }
                (void)in; return true; }
            case kTurnLean: { // another stroke gets the weight
                const int i = pick(from, to, [&](int k) { return !hit[k].dead && !onBeat(hit[k].at) && hit[k].vel < .9f * loud && still(k); }); if (i < 0) return false;
                for (int k = hit[i].from; k < hit[i].to; ++k) out[k].vel = std::min(1.f, out[k].vel * 1.3f); if (i) for (int k = hit[i - 1].from; k < hit[i - 1].to; ++k) out[k].vel *= .92f; return true; }
            case kTurnLift: { // the palm comes off the strings for one stroke
                const int i = pick(from, to, [&](int k) { return hit[k].palm && still(k) && ((k > 0 && hit[k - 1].palm) || (k + 1 < m && hit[k + 1].palm)); }); if (i < 0) return false;
                for (int k = hit[i].from; k < hit[i].to; ++k) { out[k].how &= (uint8_t)~(3 << 3); out[k].vel = std::min(1.f, out[k].vel * 1.14f); out[k].len = std::max(out[k].len, .95f * gap(i)); } return true; }
            case kTurnThumb: { // the thumb along with a treble string
                int low = -1; const int i = pick(from, to, [&](int k) { return one(k) && still(k) && !hit[k].palm && onBeat(hit[k].at) && note(k).str >= 3 && thumbFor(k) >= 0; }); if (i < 0) return false; low = thumbFor(i); ChopNote y = note(low); const float was = y.at + y.len; y.at = hit[i].at; y.how = kPlayPick; y.vel = .82f * hit[i].vel; y.push = 0;
                y.len = std::max(3.f, std::min(was > y.at + 1 ? was - y.at : note(i).len, end - y.at)); for (int k = 0; k < n; ++k) if (out[k].str == y.str) { if (out[k].at < y.at - .05f && out[k].at + out[k].len > y.at) out[k].len = y.at - out[k].at; else if (out[k].at > y.at && out[k].at < y.at + y.len) y.len = out[k].at - y.at; } put(y); return true; }
            case kTurnRake: { // the pick drags over two dead strings into the note
                const int i = pick(from, to, [&](int k) { return k > 0 && one(k) && still(k) && !hit[k].palm && note(k).str >= 3 && hit[k].vel > .85f * loud && std::min(note(k).len, gap(k)) / ms > 170 && (hit[k].at - hit[k - 1].at) / ms > 150; }); if (i < 0) return false;
                const ChopNote x = note(i); for (int k = 0; k < 2; ++k) { ChopNote y = x; y.at -= (52 - 26 * k) * ms; y.len = 18 * ms; y.str = (uint8_t)(x.str - 2 + k); y.vel = (.42f + .08f * k) * x.vel; y.how = (uint8_t)(kPlayChk | 3 << 3 | 1 << 5); y.push = 0; for (int q = 0; q < n; ++q) if (out[q].str == y.str && out[q].at < y.at && out[q].at + out[q].len > y.at) out[q].len = y.at - out[q].at; put(y); } return true; }
            case kTurnMordent: { // a long note starts with a flick of the finger to the step above
                const int i = pick(from, to, [&](int k) { if (!one(k) || !still(k) || hit[k].palm || chopKind(note(k)) != kPlayPick || note(k).deg < 1 || info.role == 0) return false; const int key = chopLickKey(info, note(k)); return std::min(note(k).len, gap(k)) / ms > 430 && (fits(key + 1) || fits(key + 2)); }); if (i < 0) return false;
                ChopNote& x = note(i); const float a = (92 + 22 * d.next()) * ms, b = (70 + 16 * d.next()) * ms, len = x.len; ChopNote y = x, z = x; const int key = chopLickKey(info, x); y.at += a; y.len = b; y.deg = (int8_t)(x.deg + (fits(key + 2) ? 2 : 1)); y.how = kPlayHammer; y.vel *= .84f; z.at += a + b; z.len = len - a - b; z.how = kPlayHammer; z.vel *= .8f; x.len = a; put(y); put(z); return true; }
            case kTurnSlur: { // the left hand plays a note the pick had
                const int i = pick(from, to, [&](int k) { if (k == 0 || !one(k) || !one(k - 1) || !still(k) || hit[k].palm || hit[k - 1].palm || chopKind(note(k)) != kPlayPick || note(k).str != note(k - 1).str) return false; const int step = std::abs(note(k).deg - note(k - 1).deg); return step > 0 && step < 5 && (hit[k].at - hit[k - 1].at) / ms < 270 && hit[k - 1].stop > hit[k].at - .7f && !onBeat(hit[k].at); }); if (i < 0) return false;
                ChopNote& x = note(i); x.how = as(x.how & 0x80, kPlayHammer); x.vel *= .9f; note(i - 1).len = hit[i].at - hit[i - 1].at + .25f; return true; }
            case kTurnPush: { // a note of a line comes before its beat and rings into it
                const float lead = six && info.bpm < 126 ? 3 : 6; const int i = info.role == 3 ? -1 : pick(from, to, [&](int k) { return k > 0 && one(k) && still(k) && !hit[k].palm && onBeat(hit[k].at) && hit[k].at - hit[k - 1].at > lead + 2.9f; });
                if (i < 0) return false; ChopNote& x = note(i); quiet(x.at - lead); x.at -= lead; x.len += lead; x.push = -2; return true; }
            case kTurnLate: { // a note of a melody lets the beat go by
                const float late = six && info.bpm < 126 ? 3 : 6; const int i = info.role != 2 ? -1 : pick(from, to, [&](int k) { return k > 0 && one(k) && still(k) && onBeat(hit[k].at) && std::min(note(k).len, gap(k)) > late + 5.9f; });
                if (i < 0) return false; ChopNote& x = note(i); x.at += late; x.len -= late; return true; }
            case kTurnOther: { // the fingers take another string of the grip they hold
                const int low = strings > 4 ? 3 : 1, last = info.inst == kLickBanjo ? 4 : strings; if (info.role != 1 && info.role != 3) return false; int best = -1;
                auto mate = [&](int k) { int got = -1, seen = 0; const int b0 = (int)((hit[k].at + .05f) / bar), s = note(k).str; for (int j = std::max(0, k - 12); j < std::min(m, k + 13); ++j) if (j != k && one(j) && (int)((hit[j].at + .05f) / bar) == b0 && chopKind(note(j)) == kPlayPick && std::fabs(hit[j].at - hit[k].at) < 24.1f) { const int q = note(j).str; if (q == s || q < low || q > last || (k > 0 && note(k - 1).str == q) || (k + 1 < m && note(k + 1).str == q)) continue; if (d.next() * ++seen < 1) got = j; } return got; };
                const int i = pick(from, to, [&](int k) { return k > 0 && one(k) && still(k) && !hit[k].palm && !onBeat(hit[k].at) && note(k).str >= low && note(k).str <= last && hit[k].vel < .9f * loud && chopKind(note(k)) == kPlayPick; }); if (i < 0 || (best = mate(i)) < 0) return false;
                const ChopNote y = note(best); ChopNote& x = note(i); for (int k = 0; k < n; ++k) if (out[k].str == y.str && out[k].at < x.at && out[k].at + out[k].len > x.at) out[k].len = x.at - out[k].at; float room = end - x.at; for (int k = 0; k < n; ++k) if (out[k].str == y.str && out[k].at > x.at) room = std::min(room, out[k].at - x.at); x.str = y.str; x.deg = y.deg; x.len = std::min(x.len, room); return true; }
            case kTurnOctave: { // a bass line jumps up: two strings and two frets
                const int i = info.role != 0 ? -1 : pick(from, to, [&](int k) { return k > 0 && one(k) && still(k) && !onBeat(hit[k].at) && note(k).str <= 2 && note(k).deg <= 10 && chopKind(note(k)) == kPlayPick && one(k - 1) && (note(k - 1).deg == 0 || std::abs(note(k - 1).deg - note(k).deg - 2) < 5); }); if (i < 0) return false;
                ChopNote& x = note(i); x.str = (uint8_t)(x.str + 2); x.deg = (int8_t)(x.deg + 2); x.vel = std::min(1.f, x.vel * 1.06f); x.len = std::min(x.len, gap(i)); for (int k = 0; k < n; ++k) if (out[k].str == x.str && out[k].at < x.at && out[k].at + out[k].len > x.at) out[k].len = x.at - out[k].at; return true; }
        }
        return false;
    }
    int i0(float t) const { for (int i = 0; i < m; ++i) if (std::fabs(hit[i].at - t) < .05f) return i; return -1; }
    // the lowest string touched in the beats before this stroke, if the hand still holds it
    int thumbFor(int k) { const ChopNote& x = note(k); int low = -1; const float top = bar * std::floor((x.at + .05f) / bar); for (int j = k - 1; j >= 0 && hit[j].at >= top - .05f; --j) if (one(j) && (low < 0 || note(j).str < note(low).str)) low = j; if (low < 0 || note(low).str >= x.str - 1 || chopKind(note(low)) != kPlayPick) return -1; const int a = note(low).deg, b = x.deg; return a && b && std::abs(a - b) > 4 ? -1 : low; }

    // Does this bar say what an earlier one has said? Three strokes in four at the same place, on the same string and fret.
    bool repeats(int b) const { for (int c = 0; c < b; ++c) { int mine = 0, same = 0, theirs = 0; const float a0 = b * bar - .05f, c0 = c * bar - .05f; for (int j = 0; j < n; ++j) theirs += out[j].at >= c0 && out[j].at < c0 + bar;
            for (int i = 0; i < n; ++i) if (out[i].at >= a0 && out[i].at < a0 + bar) { ++mine; for (int j = 0; j < n; ++j) if (out[j].str == out[i].str && out[j].deg == out[i].deg && std::fabs((out[j].at - c0) - (out[i].at - a0)) < .3f) { ++same; break; } } if (mine > 2 && same * 4 >= 3 * std::max(mine, theirs)) return true; } return false; }

    // `often`: how many changes a bar gets on average; the first time round `first`, but a bar that repeats an earlier one gets some then too: nobody plays the same bar twice. `room`: how many times as many of one kind it may be.
    void play(long pass, uint32_t seed, int index, float often, float first, float room) {
        const int bars = std::min(64, (int)std::lround(end / bar)); int had[kTurns] = {}; const char* likes = kTurnLikes[std::clamp((int)info.sub, 0, 10)]; bool again[64] = {}; if (!pass) for (int b = 1; b < bars; ++b) again[b] = repeats(b);
        for (int b = 0; b < bars; ++b) {
            const float want = pass ? often : again[b] ? std::max(first, .6f * often) : first; if (want < .01f) continue;
            d.s = chopHash(seed, (uint32_t)index, (uint32_t)(pass * bars + b), 601); d.next(); const bool last = b == bars - 1, four = (b & 3) == 3; int k = (int)(want * (last ? 1.35f : four ? 1.15f : 1.f) + d.next()); uint32_t here = 0;
            for (int tries = 0; k > 0 && tries < 16; ++tries) { float w[kTurns], sum = 0; for (int q = 0; q < kTurns; ++q) { w[q] = (room < 1.5f && here >> q & 1) || had[q] >= kTurnMost[q] * room || (q == kTurnStop && !four && !last) || (q == kTurnWalk && !(b & 1)) ? 0.f : (float)(likes[q] - '0') * (q == kTurnWalk && (four || last) ? 2.5f : 1.f); sum += w[q]; }
                if (sum <= 0) break; float r = d.next() * sum; int q = 0; while (q < kTurns - 1 && (r -= w[q]) >= 0) ++q; here |= 1u << q; if (!turn(q, b * bar, (b + 1) * bar)) continue; ++had[q]; --k; gather(); } }
    }
};
