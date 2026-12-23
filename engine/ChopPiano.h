// A pianist's two hands and right foot (1.16, dev/LEDGER-116.md), for the licks that tools/keys_116.txt writes out for a piano. The writing has every key of both hands, how long it sounds with the pedal
// down, its weight in the chord and how far ahead of the beat the tune is. Here are the key and the chord you hold, and what no two times round have in common.
// Whatever has no strings to pluck plays them, an electric piano or a pad as well. A guitar takes their notes as a plain phrase.
// Everything comes from the seed, the lick and the time round, so a song plays the same way every time.
#pragma once
// (included by Chops.h, inside namespace engine, after ChopHands.h)

constexpr uint8_t kChopFoot = 7;               // ChopNote::str of the pedal, down for as long as the note is long
enum { kLeftHand = 1, kRightHand, kRightFoot }; // the same while a pass is built; once it is, a note has its key, no string, and its hand in `how`

// What changes when it comes round again, or when a bar repeats one before it: a weak note between the beats is let go, two neighbours in a broken chord change places, a chord is rolled, a grace note falls into an accent, the bass gets its lower octave or gives it up.
inline int chopPianoTurns(ChopNote* out, int n, int most, const ChopInfo& info, long take, uint32_t seed, int index, float vary) {
    const float over = std::max(0.f, vary - .5f), often = 2.4f * std::min(vary, .5f) + 3.2f * over, first = 1.6f * over; if (often < .01f) return n; // in a bar
    const float bar = 12.f * chopMeter(info), ms = info.bpm / 5000.f; ChopDice d{chopHash(seed, (uint32_t)index, (uint32_t)take, 401)}; d.next();
    auto with = [&](int i, int j) { return out[j].str == out[i].str && std::fabs(out[j].at - out[i].at) < .1f; };
    auto alone = [&](int i) { for (int j = 0; j < n; ++j) if (j != i && with(i, j)) return false; return true; }; // the only key its hand strikes there
    auto after = [&](int i) { int k = -1; for (int j = 0; j < n; ++j) if (out[j].str == out[i].str && out[j].at > out[i].at + .1f && (k < 0 || out[j].at < out[k].at)) k = j; return k; };
    auto beat = [](const ChopNote& x) { return std::fmod(x.at + .1f, 12.f) < .2f; };
    const int bars = std::min(64, chopBarCount(info, false)); bool again[64] = {}; if (!take) for (int b = 1; b < bars; ++b) for (int c = 0; c < b && !again[b]; ++c) { int mine = 0, same = 0, theirs = 0; const float b0 = b * bar - .1f, c0 = c * bar - .1f; // the first time round it is as written, but a bar that repeats one before it isn't played the same
        for (int j = 0; j < n; ++j) theirs += out[j].at > c0 && out[j].at < c0 + bar; for (int i = 0; i < n; ++i) if (out[i].at > b0 && out[i].at < b0 + bar) { ++mine; for (int j = 0; j < n; ++j) if (out[j].str == out[i].str && out[j].deg == out[i].deg && std::fabs((out[j].at - c0) - (out[i].at - b0)) < .3f) { ++same; break; } } again[b] = mine > 2 && same * 4 >= 3 * std::max(mine, theirs); }
    for (int b = 0; b < bars; ++b) for (float want = take ? often : again[b] ? std::max(first, .6f * often) : first; want >= 1 || (want > .01f && d.next() < want); want -= 1) {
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

// Does a pianist have this phrase of plain notes (1.16)? On a piano or an electric piano, unless the Variance knob is at 0: there it plays exactly as written, and so it does in a project from before 1.16 until the knob moves or another phrase is picked.
inline bool chopOnPiano(const ChopSettings& s, bool piano, float vary) { return piano && !chopByPiano(std::clamp((int)s.chop, 0, kNumChops - 1)) && vary > .005f && (s.player || vary != .5f); }

// A phrase that is only notes, under a pianist's hands (1.16; until then a piano played it like a machine, every key as written). The left hand takes the bass and whatever the right can't span; in a chord the highest key sings, the middle ones are only
// touched, and no chord goes down as one block; a line is bound finger to finger where it was written long; and where chords or a broken chord are meant to ring, the pedal carries them and changes with the harmony. In ticks, with the notes in scale steps
// over `home`; they come out as a piano part's, and `part` says so. Returns the count.
inline int chopPianoPart(ChopNote* out, int n, int most, ChopNote* foot, int& feet, ChopInfo& part, int pc, int home, int scale, float end, uint32_t seed, int index, long take, float vary) {
    const char style = chopStyle(part); const int role = part.role; ChopDice d{chopHash(seed, (uint32_t)index, (uint32_t)take, 431)}; d.next(); const float wide = std::min(1.5f, 2 * vary), calm = style == 'm' || style == 'h' ? .55f : style == 'g' ? .8f : 1.f; // how freely a chord spreads: a club chord hardly
    part.inst = kLickKeys; part.root = (uint8_t)(((pc % 12) + 12) % 12); part.scale = (uint8_t)scale; part.major = !chopMinor(scale); part.loose = style == 'm' ? 7 : style == 'h' ? 8 : style == 'g' ? 10 : 13;
    std::stable_sort(out, out + n, [](const ChopNote& a, const ChopNote& b) { return a.at != b.at ? a.at < b.at : a.deg * 4 + a.alt < b.deg * 4 + b.alt; });
    static thread_local int key[kChopMost]; float middle = 0; for (int i = 0; i < n; ++i) { key[i] = home + chopSemis(out[i].deg, scale, out[i].alt); middle += (float)key[i] / (float)std::max(1, n); }
    static const float place[4] = {1.04f, .86f, .96f, .89f}, beats[4] = {1.03f, .95f, 1, .96f}; int chords = 0, bound = 0, strokes = 0;
    for (int i = 0; i < n;) { int j = i; while (j < n && out[j].at - out[i].at < .1f) ++j; const int many = j - i, top = key[j - 1]; const float next = j < n ? out[j].at : end + out[0].at, gap = next - out[i].at; const int q = (int)std::lround(out[i].at / 3) & 3, beat = (int)(out[i].at / 12 + .02f) & 3;
        ++strokes; chords += many > 2; bound += out[i].len > .7f * gap; const float touch = 1 + ((q == 0 ? place[0] * beats[beat] : place[q]) - 1) * wide * (many > 2 ? .6f : 1.f), roll = d.next();
        for (int k = i; k < j; ++k) { ChopNote& x = out[k]; const bool left = role == 0 || (many > 1 ? top - key[k] > 12 || (many > 3 && k == i && top - key[k] > 9) : role == 3 && key[k] < middle - 5); const int up = k - i; float w = 1, lead = 0;
            if (many > 1) { w = k == j - 1 ? 1.07f : k == i ? .93f : .82f; lead = (k == j - 1 ? -5.f : k == i ? 0.f : 4 + 7 * d.next()) + (roll < .18f && many > 2 && gap > 11.9f ? 9.f * up : 0); } // the tune first, the inner keys after it, and now and then a chord opens like a hand
            x.vel = std::clamp(x.vel * touch * (1 + (w - 1) * std::min(1.f, wide)), .06f, 1.f); x.push = (int8_t)std::lround(std::clamp(lead * calm, -100.f, 100.f));
            x.len = role == 2 || role == 0 || many == 1 ? x.len > .82f * gap ? gap * (1 + .05f * (d.next() - .2f)) : std::min(x.len * (1.12f + .24f * (d.next() - .5f) * wide), .95f * gap) : x.len * (1 + .16f * (d.next() - .5f) * wide);
            x.str = left ? kLeftHand : kRightHand; x.how = kPlayPick; x.alt = 0; x.key = -1; x.deg = (int8_t)std::clamp(key[k] - kLickOpen[kLickKeys][x.str - 1], -24, 88); }
        i = j; }
    // the pedal: under chords that are written to ring, under a broken chord, and under a slow tune; down just after a new harmony, up as the next one comes
    const bool rings = role == 3 ? style != 'm' || part.bpm < 116 : role == 1 ? bound * 3 > strokes * 2 && chords : role == 2 && (style == 's' || style == 'l'); if (!rings || vary < .005f) return n;
    const float ms = part.bpm / 5000.f, step = role == 2 ? 12.f : 24.f; uint32_t before = 0; float from = -1; auto pedal = [&](float a, float b) { if (feet < 63 && b - a > 6) { ChopNote f{a, b - a, 0, 0, .7f}; f.str = kRightFoot; f.how = kPlayPick; foot[feet++] = f; } };
    for (float t = 0; t < end - .1f; t += step) { uint32_t now = 0; for (int i = 0; i < n; ++i) if (out[i].at > t - .1f && out[i].at < t + step - .1f) now |= 1u << (out[i].deg + kLickOpen[kLickKeys][out[i].str - 1]) % 12; if (!now) continue;
        const bool same = from >= 0 && !(now & ~before) && t - from < (role == 3 ? 47.f : 95.f); if (same) continue; if (from >= 0) pedal(from, t - 4 * ms); from = t + (t > .1f ? 52 : 20) * ms; before = now; } // it stays down as long as the harmony does, two bars at most
    if (from >= 0) pedal(from, end - 6 * ms); return n;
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
