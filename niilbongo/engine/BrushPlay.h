// How a jazz drummer's two brushes play a groove (1.1.0): which hand holds which pad, Flair in brush language, and a left brush that leaves the head
// for every stroke of its own hand and comes back after it. For the Jazz kit's brush grooves only; Groove.h includes this file.
#pragma once

namespace nb {

namespace brush {
enum { LSlap = 3, Swish = 4, FootHat = 8, Ride = 15, LTap = 18, Swirl = 19, Kick = 24, Tap = 32, Accent = 33, Slap = 34, Flick = 35, Line = 36, RCircle = 37, Circle = 38, Zip = 39, Roll = 40, Rim = 41, HiTom = 42, FloorTom = 43 };
inline bool foot(int pad) { return pad == Kick || pad == FootHat || pad == 0; }
inline bool left(int pad) { return pad == LSlap || pad == LTap || pad == Swirl || pad == Line || pad == Circle || pad == Roll || pad == Rim; } // the right hand has the rest
inline bool glides(int pad) { return pad == Swish || pad == Swirl || pad == Line || pad == RCircle || pad == Circle || pad == Roll; }          // the brush stays on the head for as long as the note
inline float lasts(int pad) { return pad == Zip ? 100.f : pad == Rim ? 75.f : pad == LSlap || pad == Slap ? 130.f : 150.f; }                     // milliseconds: a stroke that rings as made

// Fills written by hand. Three places to a beat (0 the beat, 2 the skip note, 1 the middle of a triplet), or sixteenths where nothing swings; a letter
// for the stroke, its strength in hundredths, and B with a strength where the kick joins in. t tap, a accent, k slap, z zip, f floor tom: the right hand.
// L tap, K slap: the left. The hands alternate, no hand has to be in two places, and toms are few and soft (Eetu, on an older fill: "annoying").
constexpr int kFills = 4;
constexpr const char* kSwung1[kFills] = {"0a58 1L34 2k66", "0L36 2a64B40", "0t44 1L38 2a62", "0k60 1L36 2a58B38"};
constexpr const char* kSwung2[kFills] = {"0k60 1L34 2t44 3a58 4L38 5a66B42", "0L36 2a58 3t42 4L36 5k68B42", "0a56 2a58 4L40 5a66B40", "0t44 1L34 2a60 3k56 4L38 5f54"};
constexpr const char* kSwung4[kFills] = {"0t46 2a58 3t42 4L36 5a60B38 6t42 7L36 8k62 9a56 10L40 11k70B44", "0a56 1L32 2t44 3L36 4t46 5a62B40 6L34 7t44 8k64 9L38 10t48 11k70B44",
                                         "0k64B46 3t40 5a60 6L34 8k64B40 9L36 10t44 11a68", "0a58 1L32 2a54 3L33 4a57 5L34 6a60 7L36 8a63 9L38 10a67 11L42"};
// above 160 beats a minute: eighths, and quarter triplets over two beats
constexpr const char* kFast1[kFills] = {"0a58 2k66B40", "0L38 2a64", "0k60 2L42", "2k66B40"};
constexpr const char* kFast2[kFills] = {"0k60 2L36 3t44 5a64B40", "0a58 2a60 3L38 5k68B42", "0a60 2L40 4a64", "0L36 2a60 3L38 5a66"};
constexpr const char* kFast4[kFills] = {"0k58 2L36 3t44 5a60B38 6L38 8L42 9a62 11k70B42", "0a58 2t40 3L38 5a60 6L36 8k62B38 9L40 11a70B42", "0a58 2L38 4a60 6L40 8a64 10L44", "0k60B40 3t42 5a60 6L38 8a62 9L40 11k70B44"};
constexpr const char* kStraight1[kFills] = {"0a56 2k64B38", "0t42 1L34 2a62 3L38", "0k58 3a62", "0L36 2a62 3L36"};
constexpr const char* kStraight2[kFills] = {"0k58 2L34 3a58 4t42 6a64B40", "0a56 3a58 4L36 6k66B40 7L36", "0t44 2a56 3L36 4t42 5L36 6k66", "0a56 1L32 3a58 5L36 6a62B38"};
constexpr const char* kStraight4[kFills] = {"0k58 2t42 3a56 5L36 6a60B38 8t44 10L38 11a60 12k64 14a66B42", "0a56 2L34 4k60 7a56B38 8L36 10k62 12t46 13L40 14a68B42",
                                            "0t44 1L32 3a58 4L34 6k60 8t42 9L36 11a62B38 13L38 14k68B42", "0k60B42 4t40 6a58 7L34 10k62B38 12L38 13t44 14a66"};
constexpr const char* kWaltz[kFills] = {"0k58 1L34 2t44 3a60 4L36 5t46 6a64 7L40 8a68B42", "0t44 2a58B40 3L34 4t42 5a60 6L36 7t48 8k68B42", "0a56 2k60 4L36 5a62B40 7L40 8a68", "0k60 2L36 3a58 5L38 6k62 7L38 8a66B40"};

struct Stroke { float at; uint8_t pad; float vel, kick; };
}

// Flair for brushes, on a groove laid out over eight bars. Its fills are brush fills, its hits slaps and accents off the beat, its variations comping (skip
// notes that fall away or move, a few soft strokes, an answer of the kick), and in its pauses both brushes leave the head.
// swung: the groove is written in triplets; swing: how far its skip notes sit beside the fourth sixteenth. Strokes that glide keep their whole length here
template <class List> inline void brushFlair(List& v, const Flair& f, int number, uint64_t mask, int total, int bar, float bpm, bool swung, float swing, float feel) {
    using namespace brush; const float ms = std::clamp(bpm, 40.f, 400.f) / 15000; const int bars = total / bar, unit = swung ? 3 : 4, beats = bar / 4; const bool fast = swung && bpm > 160, slow = bpm < 84;
    uint32_t seed = f.seed * 2654435761u + (uint32_t)number * 97u + 1; auto rnd = [&] { seed = seed * 1664525u + 1013904223u; return (seed >> 8 & 0xFFFF) / 65536.f; };
    uint32_t ps = seed ^ 0x27D4EB2Fu; auto pr = [&] { ps = ps * 1664525u + 1013904223u; return (int)(ps >> 9 & 0xFFFF) / 32767.5f - 1; }; auto off = [&](float sd) { return feel * ms * sd * 1.22f * (pr() + pr()); }; // a player's own unevenness, sd in milliseconds
    bool stick = false; for (auto& h : v) stick |= h.pad == Ride; // the right hand holds a stick on the ride: what it adds is played there
    auto place = [&](int b, int i, bool triplet) { return b * bar + (swung ? i / 3 * 4 + (i % 3 == 0 ? 0.f : i % 3 == 1 ? 4 / 3.f : triplet ? 8 / 3.f : 3 + swing) : i + (i & 1 ? swing : 0.f)); };
    auto add = [&](float at, int pad, float vel) { if (!(mask >> pad & 1)) return; at = std::clamp(at, 0.f, total - .02f); v.push_back({at, (uint8_t)pad, (uint8_t)std::clamp((int)std::lround(at), 0, 255), std::clamp(vel, .05f, .95f), std::min(foot(pad) ? 2.f : lasts(pad) * ms, total - at)}); };
    auto hand = [&](int pad, float vel, float& level) { level = vel; return stick && !left(pad) && !foot(pad) ? (level = vel * .85f, (int)Ride) : pad; };
    auto becomes = [&](GrooveHit& h, int pad) { if (mask >> pad & 1) h.pad = (uint8_t)pad; }; // a pad that the kit does without leaves the stroke as it was
    auto near_ = [&](float at, float gap, auto which) { typename std::remove_reference<decltype(v[0])>::type* best = nullptr; for (auto& h : v) if (h.vel > 0 && !glides(h.pad) && which(h.pad) && std::fabs(h.at - at) < gap && (!best || std::fabs(h.at - at) < std::fabs(best->at - at))) best = &h; return best; };
    auto rightOnes = [](int pad) { return !left(pad) && !foot(pad); }; auto leftOnes = [](int pad) { return left(pad); }; auto kicks = [](int pad) { return pad == Kick || pad == 0; };
    auto tidy = [&] { v.cut(std::remove_if(v.begin(), v.end(), [](const GrooveHit& h) { return h.vel <= 0; })); };
    auto lift = [&](float from, float to, bool leftToo, bool rightToo) { // the brushes that glide are off the head from here to there
        const size_t n = v.size(); for (size_t i = 0; i < n; ++i) { GrooveHit& h = v[i]; if (!glides(h.pad) || !(left(h.pad) ? leftToo : rightToo) || h.at >= to || h.at + h.len <= from) continue;
            const float end = h.at + h.len; if (end > to + 60 * ms) { GrooveHit back = h; back.at = to; back.len = end - to; back.step = (uint8_t)std::clamp((int)std::lround(to), 0, 255); v.push_back(back); }
            if (h.at < from - 60 * ms) v[i].len = from - v[i].at; else v[i].vel = 0; }
        tidy(); };
    for (int part : {FVary, FHits, FFill, FPause}) { const FlairPart& q = f.part[part]; if (q.every <= 0 || q.amount <= 0) continue;
        const float a = q.amount; int before = -1; const int len = bar == 16 ? std::clamp((int)q.len, 1, 16) : q.len >= 16 ? bar : q.len >= 8 ? bar / 2 : std::max(1, (int)q.len);
        for (int b = 0; b < bars; ++b) { if ((b + 1) % q.every) continue;
            const float w0 = b * bar + (q.pos == 0 ? 0 : q.pos == 1 ? (bar - len) / 2 : bar - len), w1 = w0 + len; auto in = [&](const GrooveHit& h) { return h.at >= w0 - .35f && h.at < w1 - .35f; };
            if (part == FVary) {
                for (size_t i = 0, n = v.size(); i < n; ++i) { GrooveHit& h = v[i]; if (!in(h) || foot(h.pad) || glides(h.pad) || left(h.pad) || h.pad == Accent || h.pad == Slap) continue;
                    const float beat = std::floor((h.at + .35f) / 4) * 4, late = h.at - beat; if (late < .5f) continue; // the beats stay: they are the time
                    const float r = rnd(), k = rnd(); if (r > a * .55f) { if (!fast && r > 1 - a * .12f) { becomes(h, stick ? Ride : Accent); h.vel = std::max(h.vel, .5f + .1f * k); } continue; }
                    if (k < .6f) h.vel = 0; else { const float to = h.at + (k < .8f ? 4 : -4); if (to >= w0 && to < w1 - .35f && !near_(to, 1, rightOnes)) { h.at = to; h.step = (uint8_t)std::clamp((int)std::lround(to), 0, 255); } } }
                tidy();
                const int more = (int)std::lround(a * (1.5f + 3 * rnd()) * len / bar * (fast ? .7f : 1.f)); // soft strokes of the left hand, seldom in the same place
                for (int j = 0; j < more; ++j) for (int t = 0; t < 6; ++t) { const int beat = std::min(beats - 1, (int)(rnd() * beats)), i = swung ? beat * 3 + (fast || rnd() < .45f ? 2 : 1) : beat * 4 + (rnd() < .5f ? 1 : 3); const float at = place(b, i, false) + off(9);
                    if (at < w0 || at >= w1 - .35f || near_(at, 150 * ms, leftOnes) || near_(at, 55 * ms, rightOnes)) continue; add(at, LTap, .25f + .12f * rnd()); break; }
                if (rnd() < a * .8f) for (int t = 0; t < 4; ++t) { const int beat = std::min(beats - 1, (int)(rnd() * beats)); const float at = place(b, swung ? beat * 3 + 2 : beat * 4 + 2, false) + off(6); if (at < w0 || at >= w1 || near_(at, 1.6f, kicks)) continue; add(at, Kick, .33f + .1f * rnd()); break; } }
            else if (part == FHits) { bool last = false;
                for (int i = 0; i < beats * unit; ++i) { if (swung ? i % 3 != 2 : i % 4 != 2 && i % 4 != 3) continue; const float at = place(b, i, false); const float r = rnd(), k = rnd(), l = rnd(); if (at < w0 || at >= w1) continue;
                    if (r > a * .55f * (last ? .3f : 1.f)) { last = false; continue; } last = true; float vel = .5f + .13f * l, level = vel; const int pad = k < .3f ? Slap : Accent;
                    GrooveHit* const own = near_(at, .8f, rightOnes); bool hurry = false; for (auto& h : v) hurry |= h.vel > 0 && &h != own && !glides(h.pad) && rightOnes(h.pad) && std::fabs(h.at - (own ? own->at : at)) < 115 * ms; const bool free = !near_(at, 150 * ms, leftOnes);
                    if (hurry && free) { if (own) own->vel = 0; add(at + off(8), LSlap, vel * .92f); } // no time for the right hand, whose next stroke is close: the left one's
                    else if (own) { becomes(*own, hand(pad, vel, level)); own->vel = std::max(own->vel, level); own->len = std::min(lasts(own->pad) * ms, total - own->at); } // the stroke that is there speaks up
                    else if (!hurry) { const int p = hand(pad, vel, level); add(at + off(8), p, level); }
                    if (rnd() < .4f && !near_(at, 1.6f, kicks)) add(at + off(5), Kick, .35f + .08f * rnd()); } }
            else if (part == FFill) {
                // which phrase: as many beats as the window has, a ballad's at twice the speed over its last two beats
                const int want = (len + 3) / 4, over = bar == 12 ? 3 : want > 2 ? 4 : want, pick = before < 0 ? std::min(kFills - 1, (int)(rnd() * kFills)) : (before + 1 + std::min(kFills - 2, (int)(rnd() * (kFills - 1)))) % kFills /* never the same one twice in a row */; const bool dbl = slow && swung && bar == 16; const int size = dbl ? std::min(4, over * 2) : over;
                before = pick; const char* s = bar == 12 && swung ? kWaltz[pick] : swung ? (fast ? (size == 1 ? kFast1 : size == 2 ? kFast2 : kFast4) : (size == 1 ? kSwung1 : size == 2 ? kSwung2 : kSwung4))[pick] : (size == 1 ? kStraight1 : size == 2 ? kStraight2 : kStraight4)[pick];
                Few<Stroke, 32> o; bool middle[16] = {}; const float begins = w1 - size * 4 * (dbl ? .5f : 1.f);
                for (int go = 0; go < 2; ++go) for (const char* c = s; *c;) { int i = 0; while (*c >= '0' && *c <= '9') i = i * 10 + *c++ - '0'; const char how = *c++; int hard = 0, low = 0; while (*c >= '0' && *c <= '9') hard = hard * 10 + *c++ - '0'; if (*c == 'B') { ++c; while (*c >= '0' && *c <= '9') low = low * 10 + *c++ - '0'; } while (*c == ' ') ++c;
                    if (!go) { if (swung && i % 3 == 1) middle[i / 3 & 15] = true; continue; }
                    const float at = begins + (place(0, i, swung && middle[i / 3 & 15]) ) * (dbl ? .5f : 1.f); if (at < w0 - .05f) continue;
                    o.push_back({at, (uint8_t)(how == 'a' ? Accent : how == 'k' ? Slap : how == 'z' ? Zip : how == 'f' ? FloorTom : how == 'L' ? LTap : how == 'K' ? LSlap : Tap), hard / 100.f, low / 100.f}); }
                const float least = .3f + .36f * std::max(0.f, 1 - 2 * a), loud = (.88f + .24f * a) * (slow ? .82f : 1.f); // under 50 % its quiet strokes stay away, above it gets louder
                size_t n = 0; for (auto& x : o) if (x.vel >= least) o[n++] = x; if (!n) continue; const float first = o[0].at, last = o[n - 1].at; bool withKick = false, leftUp = false; float firstLeft = 0; for (size_t i = 0; i < n; ++i) { withKick |= a >= .34f && o[i].kick > 0; if (left(o[i].pad) && !leftUp) leftUp = true, firstLeft = o[i].at; }
                for (auto& h : v) { if (h.at < first - 90 * ms || h.at >= w1 - .35f || glides(h.pad)) continue; if (!foot(h.pad)) h.vel = 0; else if (withKick && kicks(h.pad) && h.at >= first - .35f && std::fabs(h.at - std::round(h.at / 4) * 4) > .5f) h.vel = 0; } // the hands leave the groove; the feather on the beats and the foot hat go on
                tidy(); lift(first - 30 * ms, w1, false, true); if (leftUp && (w1 - first) / ms > 650) lift(firstLeft - 70 * ms, w1 + 150 * ms, true, false); // a bigger fill takes the left brush off the head until it is over
                for (size_t i = 0; i < n; ++i) { const Stroke& x = o[i]; const float done = last > first ? (x.at - first) / (last - first) : 1.f, at = x.at + off(5) - feel * ms * 4 * done + (left(x.pad) ? feel * ms * 3 : 0.f); float level; const int pad = hand(x.pad, x.vel * loud * (.96f + .08f * done) * (1 + .06f * pr()), level); add(std::max(at, w0), pad, level);
                    if (withKick && x.kick > 0) { if (GrooveHit* h = near_(x.at, .6f, kicks)) h->vel = std::max(h->vel, x.kick); else add(at, Kick, x.kick); } }
                if (!left(o[n - 1].pad)) for (auto& h : v) if (rightOnes(h.pad) && !glides(h.pad) && h.at > w1 - .35f && h.at - last < 100 * ms) h.vel = 0; // after a last loud stroke the hand is not back in time for the next tap
                if (q.pos == 2 && a >= .5f) { const float at = w1 >= total ? 0 : w1; float level; const int pad = hand(!left(o[n - 1].pad) && (w1 - last) / ms < 150 ? LSlap : Accent, .6f + .08f * a, level); // it lands on the next one, with the kick, and with the hand that has the time
                    if (left(pad)) { for (auto& h : v) if (left(h.pad) && !glides(h.pad) && std::fabs(h.at - at) < 1) h.vel = 0; add(at + off(3), pad, level * .95f); } else if (GrooveHit* h = near_(at, .5f, rightOnes)) { becomes(*h, pad); h->vel = std::max(h->vel, level); } else add(at + off(3), pad, level);
                    if (GrooveHit* h = near_(at, .5f, kicks)) h->vel = std::max(h->vel, .5f); else add(at + off(3), Kick, .5f); } }
            else { float one = 1e9f; for (auto& h : v) if (in(h) && kicks(h.pad)) one = std::min(one, h.at); // a pause: up to 33 % the feet go on, to 66 % the kick, above only its first stroke, at 100 % nothing
                for (auto& h : v) if (in(h) && !glides(h.pad) && (!foot(h.pad) || a >= 1 || (a > .33f && !kicks(h.pad)) || (a > .66f && h.at > one))) h.vel = 0;
                tidy(); lift(w0 - 15 * ms, w1, true, true); }
            tidy(); } }
}

// The end of reading a brush groove: strokes of one brush that all but touch are one brush that stays on the head, and the left one leaves it 70 milliseconds before each stroke
// of its own hand and lands 75 after it. v: every stroke in the order of time; total: the groove's length in sixteenths
template <class List> inline void partBrushes(List& v, int total, float bpm) {
    using namespace brush; const float ms = std::clamp(bpm, 40.f, 400.f) / 15000;
    for (int hand = 0; hand < 2; ++hand) { int last = -1, first = -1; auto touch = [&](int i, float next) { GrooveHit& h = v[i]; const float gap = next - h.at - h.len; if (gap < 1) h.len = std::max(.05f, next - h.at); };
        for (int i = 0; i < (int)v.size(); ++i) { if (!glides(v[i].pad) || left(v[i].pad) != (hand == 0)) continue; if (last >= 0) touch(last, v[i].at); else first = i; last = i; }
        if (last >= 0 && first >= 0) touch(last, total + std::min(v[first].at, .0f)); } // strictly inside its bars
    Few<float, 512> own; for (auto& h : v) if (left(h.pad) && !glides(h.pad)) own.push_back(h.at);
    for (float t : own) { const size_t n = v.size(); const float up = t - 70 * ms, down = t + 75 * ms;
        for (size_t i = 0; i < n; ++i) { if (!glides(v[i].pad) || !left(v[i].pad)) continue; const float at = v[i].at, end = at + v[i].len; if (at >= down || end <= up) continue; // it is not on the head just then
            if (end > down + 90 * ms) { GrooveHit back = v[i]; back.at = down; back.len = end - down; back.step = (uint8_t)std::clamp((int)std::lround(down), 0, 255); v.push_back(back); }
            if (at < up) v[i].len = up - at; else v[i].vel = 0; } }
    v.cut(std::remove_if(v.begin(), v.end(), [&](const GrooveHit& h) { return h.vel <= 0 || (glides(h.pad) && h.len <= 60 * ms); }));
    std::sort(v.begin(), v.end(), [](const GrooveHit& a, const GrooveHit& b) { return a.at < b.at || (a.at == b.at && a.pad < b.pad); });
}
}
