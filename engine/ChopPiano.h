// A pianist's two hands and right foot (1.16, dev/LEDGER-116.md), for the licks that tools/keys_116.txt writes out for a piano. The writing has every key of both hands, how long it sounds with the pedal
// down, its weight in the chord and how far ahead of the beat the tune is. Here are the key and the chord you hold, and what no two times round have in common.
// Whatever has no strings to pluck plays them, an electric piano or a pad as well. A guitar takes their notes as a plain phrase.
// Everything comes from the seed, the lick and the time round, so a song plays the same way every time.
#pragma once
// (included by Chops.h, inside namespace engine, after ChopHands.h)

constexpr uint8_t kChopFoot = 7;               // ChopNote::str of the pedal, down for as long as the note is long
enum { kLeftHand = 1, kRightHand, kRightFoot }; // the same while a pass is built; once it is, a note has its key, no string, and its hand in `how`

// What changes when it comes round again: a weak note between the beats is let go, two neighbours in a broken chord change places, a chord is rolled, a grace note falls into an accent, the bass gets its lower octave or gives it up.
inline int chopPianoTurns(ChopNote* out, int n, int most, const ChopInfo& info, long take, uint32_t seed, int index, float vary) {
    const float over = std::max(0.f, vary - .5f), often = take > 0 ? 1.2f * std::min(vary, .5f) + 2.4f * over : 1.6f * over; if (often < .01f) return n; // in a bar
    const float bar = 12.f * chopMeter(info), ms = info.bpm / 5000.f; ChopDice d{chopHash(seed, (uint32_t)index, (uint32_t)take, 401)}; d.next();
    auto with = [&](int i, int j) { return out[j].str == out[i].str && std::fabs(out[j].at - out[i].at) < .1f; };
    auto alone = [&](int i) { for (int j = 0; j < n; ++j) if (j != i && with(i, j)) return false; return true; }; // the only key its hand strikes there
    auto after = [&](int i) { int k = -1; for (int j = 0; j < n; ++j) if (out[j].str == out[i].str && out[j].at > out[i].at + .1f && (k < 0 || out[j].at < out[k].at)) k = j; return k; };
    auto beat = [](const ChopNote& x) { return std::fmod(x.at + .1f, 12.f) < .2f; };
    for (int b = 0; b < chopBarCount(info, false); ++b) for (float want = often; want >= 1 || d.next() < want; want -= 1) {
        const float from = b * bar - .1f, to = from + bar; float mean = 0; int in = 0, top = -1, low = 999;
        for (int i = 0; i < n; ++i) if (out[i].at > from && out[i].at < to) { mean += out[i].vel; ++in; const int k = chopLickKey(info, out[i]); top = std::max(top, k); low = std::min(low, k); }
        if (in < 4) break; mean /= in; const float hard = 1.06f * mean;
        auto pick = [&](auto&& good) { int got = -1, seen = 0; for (int i = 0; i < n; ++i) if (out[i].at > from && out[i].at < to && good(i) && d.next() * ++seen < 1) got = i; return got; };
        auto inner = [&](int i) { const int k = chopLickKey(info, out[i]); return k != top && k != low && alone(i); };
        bool done = false; for (int tries = 0, what = d.below(5); tries < 5 && !done; ++tries, what = (what + 1) % 5) switch (what) {
            case 0: { const int i = pick([&](int k) { return inner(k) && !beat(out[k]) && out[k].vel < mean; }); if (i < 0) break; out[i] = out[--n]; done = true; break; }
            case 1: { const int i = pick([&](int k) { if (!inner(k) || beat(out[k]) || out[k].vel > hard) return false; const int j = after(k); return j >= 0 && out[j].at < to && out[j].at - out[k].at < 6.1f && inner(j) && out[j].vel < hard && out[j].deg != out[k].deg; }); if (i < 0) break; std::swap(out[i].deg, out[after(i)].deg); done = true; break; }
            case 2: { const int i = pick([&](int k) { int keys = 0; for (int j = 0; j < n; ++j) if (with(k, j)) { ++keys; if (out[j].deg < out[k].deg) return false; } return keys >= 3 && beat(out[k]) && out[k].at > 1 && out[k].vel > .85f * mean && out[k].len > 5; }); if (i < 0) break; // rolled from below, the highest on the beat
                const ChopNote at = out[i]; for (int j = 0; j < n; ++j) if (out[j].str == at.str && std::fabs(out[j].at - at.at) < .1f) { int above = 0; for (int q = 0; q < n; ++q) above += with(j, q) && out[q].deg > out[j].deg; out[j].push = (int8_t)std::max(-120, out[j].push - 24 * above); } done = true; break; }
            case 3: { const int i = pick([&](int k) { if (out[k].str != kRightHand || out[k].vel < hard || !beat(out[k]) || out[k].at < 3 || out[k].len < 5) return false; for (int j = 0; j < n; ++j) if ((with(k, j) && out[j].deg > out[k].deg) || (out[j].str == kRightHand && out[j].at < out[k].at - .1f && out[j].at > out[k].at - 2.9f)) return false; return true; }); if (i < 0 || n >= most) break;
                ChopNote g = out[i]; const int q = ((chopLickKey(info, g) - info.root) % 12 + 12) % 12; int step = 1; for (int k = 0; k < 7; ++k) if ((kChopSteps[info.scale][k] + 2) % 12 == q) step = 2; for (int k = 0; k < 7; ++k) if ((kChopSteps[info.scale][k] + 1) % 12 == q) step = 1; // from the step below
                g.deg = (int8_t)(g.deg - step); g.vel *= .55f; g.push = (int8_t)(g.push - 58); g.len = 50 * ms; out[n++] = g; done = true; break; }
            default: { const int i = pick([&](int k) { return out[k].str == kLeftHand && chopLickKey(info, out[k]) == low && beat(out[k]); }); if (i < 0) break;
                int up = -1; for (int j = 0; j < n; ++j) if (with(i, j) && out[j].deg == out[i].deg + 12) up = j;
                if (up >= 0 && out[i].vel < hard) { out[i] = out[--n]; done = true; } else if (up < 0 && out[i].deg >= 12 && alone(i) && n < most) { ChopNote g = out[i]; g.deg -= 12; g.vel *= .8f; out[n++] = g; done = true; } } }
    }
    return n;
}

// Where each key lands and how hard, when the finger leaves it, and what one keyboard can't do: a key struck by both hands at once, or again before it came up. In ticks, after the swing. `foot`: the pedal. Returns the count.
inline int chopPianoFeel(ChopNote* out, int n, int most, const ChopNote* foot, int feet, const ChopSettings& s, const ChopInfo& info, int rootPc, int minor, uint32_t held, long take, uint32_t seed, int index, float vary) {
    ChopDice d{chopHash(seed, (uint32_t)index, (uint32_t)take, 409)}; d.next(); auto dice = [&] { return d.next() + d.next() - 1; }; const float ms = info.bpm / 5000.f, bar = 12.f * chopMeter(info), wide = 2 * vary, time = chopWander(vary), loose = info.loose; // ms to ticks; how far a key strays
    int shift = ((rootPc - info.root) % 12 + 12) % 12; if (shift > 6) shift -= 12; shift += 12 * s.octave; const ChopFit fits(out, n, s, info, minor, held);
    std::sort(out, out + n, [](const ChopNote& a, const ChopNote& b) { return a.at != b.at ? a.at < b.at : a.deg < b.deg; });
    float drift = 0, arc = 1, lean[2] = {}; int bars = 0, beats = 0;
    for (int i = 0; i < n; ++i) { ChopNote& x = out[i]; const int hand = x.str == kRightHand;
        while (x.at >= bars * bar) { ++bars; drift = std::clamp(drift + (d.next() - .5f) * loose, -.5f * loose, .5f * loose); arc = 1 + .07f * dice() * wide; } // one pulse for both hands, and no two bars at one loudness
        while (x.at >= beats * 12) { ++beats; for (float& l : lean) l = .35f * loose * dice(); } // the hands drift apart by a hair and meet again
        const float finger = 1 + .06f * ((chopHash(seed, (uint32_t)index, (uint32_t)x.deg, 419 + (uint32_t)hand) >> 8 & 255) / 255.f - .5f) * wide, own = .45f * loose * dice(); // a finger is a little heavier or lighter than the next, every time
        x.vel = std::clamp(x.vel * arc * finger * (1 + .11f * dice() * wide), .04f, 1.f);
        x.at = x.at > .5f ? std::max(.5f, x.at + (x.push + drift + lean[hand] + own) * time * ms) : std::max(0.f, (x.push + 12 + own) * time * ms); // the first chord is on the beat, its tune first
        x.len = std::max(.4f, x.len + 18 * dice() * ms * wide);
        int key = fits(chopLickKey(info, x)) + shift; while (key > 108) key -= 12; while (key < 21) key += 12; x.key = (int16_t)key; x.str = 0; x.how = (uint8_t)(hand ? kRightHand : kLeftHand); x.push = 0; }
    std::sort(out, out + n, [](const ChopNote& a, const ChopNote& b) { return a.at < b.at; });
    auto down = [&](float t) { for (int i = 0; i < feet; ++i) if (t > foot[i].at && t < foot[i].at + foot[i].len) return true; return false; };
    for (int i = 0; i < n; ++i) for (int j = i + 1; j < n && out[j].at < out[i].at + out[i].len + 28 * ms; ++j) if (out[j].key == out[i].key) {
        if (out[j].at - out[i].at < 30 * ms) { out[i].vel = std::max(out[i].vel, out[j].vel); out[i].len = std::max(out[i].len, out[j].at + out[j].len - out[i].at); for (int k = j--; k + 1 < n; ++k) out[k] = out[k + 1]; --n; continue; } // both hands on one key: one blow
        out[i].len = std::max(.3f, out[j].at - out[i].at - (down(out[j].at) ? 0 : 28 * ms)); break; } // the key has to come up first; under the pedal its string sounds until the hammer is back
    for (int i = 0; i < feet && n < most; ++i) { ChopNote x = foot[i]; x.at = std::max(.5f, x.at + 10 * dice() * ms * time); x.str = kChopFoot; x.how = 0; x.key = -1; out[n++] = x; }
    return n;
}
