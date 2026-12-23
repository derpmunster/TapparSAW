// A guitarist's hands for the phrases that are only notes (1.16, dev/LEDGER-116.md). A chord written for a keyboard is no chord on a guitar: three notes close together,
// all at once, for exactly as long as written. So on a guitar's strings the phrase goes through here once its notes have keys. Chords become shapes the left hand can hold,
// strummed down on the beat and up after it, with the hand still moving over damped strings where the phrase is silent. An arpeggio is held as one shape too, and its strings
// ring into each other. A melody stays in one place on the neck and hammers its quick steps. Harmony and rhythm stay as written.
// As with the bass, everything comes from the seed, the phrase and the bar, so a song plays the same way every time.
#pragma once
// (included by Chops.h, inside namespace engine, after ChopHands.h)

// The left hand: a fret for each string, -1 for a string left out.
struct ChopShape { int8_t fret[6] = {-1, -1, -1, -1, -1, -1}; int hand = 0; float cost = 1e9f; };
// What a chord loses when one of its notes is left out, by its distance over the root: the fifth hardly matters, the third and the seventh are the chord.
inline float chopMissing(int over) { return over == 7 ? .8f : over == 0 ? 2.5f : over == 3 || over == 4 || over == 10 || over == 11 ? 6.f : 3.f; }
// The shape for a chord: `pcs` its notes as bits over the root, `top` the key written highest, `want` how many strings should sound, `hand` the fret where the hand is now.
// `rooted`: the root lies lowest, as in the big shapes; `stab`: short, so no open string that nobody can stop.
inline ChopShape chopShapeFor(uint32_t pcs, int root, int top, int want, bool rooted, bool stab, int hand, const ChopNeck& k) {
    ChopShape best; const int n = std::min(k.strings, 6); int now[6]; auto in = [&](int s, int f) { return pcs >> ((k.open[s] + f - root) % 12 + 12) % 12 & 1; };
    auto weigh = [&] { // the whole hand once every string has its fret
        uint32_t got = 0; int low = 99, high = 0, fingers = 0, barre = 99, sound = 0, open = 0, lowKey = 999, second = 999, highKey = 0, gaps = 0, last = -1;
        for (int s = 0; s < n; ++s) if (now[s] >= 0) { const int key = k.open[s] + now[s], over = ((key - root) % 12 + 12) % 12; got |= 1u << over; ++sound; if (key < lowKey) { second = lowKey; lowKey = key; } else second = std::min(second, key); highKey = std::max(highKey, key); if (last >= 0) gaps += s - last - 1; last = s; if (now[s]) { low = std::min(low, now[s]); high = std::max(high, now[s]); } else ++open; }
        if (sound < 2) return; for (int s = 0; s < n; ++s) if (now[s] > 0) { if (now[s] == low) barre = std::min(barre, s); else ++fingers; } if (barre < 99) ++fingers; if (fingers > 4 || (high < 99 && low < 99 && high - low > 3)) return;
        float c = 0; for (int q = 0; q < 12; ++q) if (pcs >> q & 1 && !(got >> q & 1)) c += chopMissing(q);
        c += (sound < want ? .8f : .2f) * std::abs(want - sound) + 1.3f * gaps + .12f * std::abs((low < 99 ? low : 0) - hand) + .06f * std::max(0, (low < 99 ? low : 0) - 7) + .22f * std::min(12, std::abs(highKey - top)) + ((highKey - top) % 12 ? .7f : 0) + (stab ? .7f : high > 4 ? .9f : high < 4 ? -.24f : 0.f) * open + .15f * fingers; // open strings belong to the chords at the nut; beside a hand up the neck they are somebody else's
        if (second - lowKey < 5 && lowKey < 47) c += lowKey == k.open[0] + 3 ? .4f : 1.2f; // two notes close together at the bottom are mud, but for the open G
        if (c < best.cost) { best.cost = c; best.hand = low < 99 ? low : 0; for (int s = 0; s < 6; ++s) best.fret[s] = (int8_t)(s < n ? now[s] : -1); } };
    auto tryAll = [&](auto&& self, int s, int p, int end, bool must) -> void {
        if (s > end) { for (int q = end + 1; q < n; ++q) now[q] = -1; weigh(); return; }
        if (p <= 4 && in(s, 0)) { now[s] = 0; self(self, s + 1, p, end, must); }
        for (int f = std::max(1, p); f <= std::min(p + 3, k.frets); ++f) if (in(s, f)) { now[s] = f; self(self, s + 1, p, end, must); }
        if (!must) { now[s] = -1; self(self, s + 1, p, end, must); } };
    if (rooted) for (int s0 = 0; s0 < std::min(3, n - 2); ++s0) { const int f0 = ((root - k.open[s0]) % 12 + 12) % 12; for (int f : {f0, f0 + 12}) if (f <= 12) for (int p = std::max(0, f - 3); p <= std::max(0, f); ++p) { if (p == 0 && f > 4) continue; for (int s = 0; s < s0; ++s) now[s] = -1; now[s0] = f; tryAll(tryAll, s0 + 1, p, n - 1, false); } }
    else for (int s0 = 0; s0 + want <= n; ++s0) for (int p = stab ? 1 : 0; p <= 14; ++p) { for (int s = 0; s < s0; ++s) now[s] = -1; tryAll(tryAll, s0, p, s0 + want - 1, true); }
    return best;
}

// Through an amp in overdrive: the root on one of the two lowest strings, its fifth and its octave over it.
inline ChopShape chopPowerShape(uint32_t pcs, int root, const ChopNeck& k) {
    const int fifth = pcs >> 7 & 1 ? 7 : pcs >> 6 & 1 ? 6 : pcs >> 8 & 1 ? 8 : 12; ChopShape x; int s = 0, f = ((root - k.open[0]) % 12 + 12) % 12; const int f1 = ((root - k.open[1]) % 12 + 12) % 12; if (f > 7 || (f1 < 3 && f > 3)) { s = 1; f = f1; }
    x.fret[s] = (int8_t)f; x.hand = f; x.cost = 0; const int low = k.open[s] + f; for (int q = 1; q <= 2 && s + q < k.strings; ++q) { const int g = low + (q == 1 ? fifth : 12) - k.open[s + q]; if (g >= 0 && g <= k.frets && (q == 1 || fifth < 12)) x.fret[s + q] = (int8_t)g; } return x;
}

// How a style strums: dead strokes in the gaps (tenths), strings in a full stroke, the hand's grid (a: sixteenths as soon as the phrase has any), how much is added under a long chord (tenths).
struct ChopStrum { float dead, fill; int strings; };
inline ChopStrum chopStrumOf(int genre, int sub) {
    static const char* const dead[7] = {"000000", "4401441226", "1002200022", "211311", "4343", "3323", "021014"}, *const fill[7] = {"333333", "2233222233", "2223222233", "222222", "4443", "3333", "322063"}, *const strings[7] = {"555555", "4455444554", "4444444444", "444444", "5555", "5555", "544654"};
    const int g = std::clamp(genre, 0, 6); auto at = [&](const char* s) { int i = 0; while (i < sub && s[i + 1]) ++i; return s[i] - '0'; }; return {at(dead[g]) * .1f, at(fill[g]) * .1f, at(strings[g])};
}

// `u` is a beat as written in beats as played (a phrase at half speed has two). Works in beats, after the swing. Returns the count.
inline int chopGuitarHands(ChopNote* out, int n, int most, float bars, float u, long pass, const ChopInfo& info, uint32_t seed, int index, float human, bool fingers, int scale, const ChopNeck& neck) {
    const bool hot = neck.hot != 0; if (n <= 0 || neck.strings < 3) return n;
    const ChopFeel feel = chopFeel(info.genre, info.sub); const float ms = info.bpm / 60000.f, h = .35f + 1.5f * human, bar = 4 * u, end = bars * bar; ChopDice d{chopHash(seed, (uint32_t)index, (uint32_t)pass, 401)}; d.next(); auto dice = [&] { return d.next() + d.next() - 1; };
    auto unit = [&](float at) { return (int)((at + .02f * u) / bar); }; auto four = [&](int b) { return (int)((pass * (long)bars + b) & 3); };
    std::stable_sort(out, out + n, [](const ChopNote& a, const ChopNote& b) { return a.at < b.at; });
    auto how = [](int kind, int palm = 0, int stagger = 0) { return (uint8_t)(kind | palm << 3 | stagger << 5); };
    // where a stroke stands: on the beat, on the eighth between, on a sixteenth
    auto place = [&](float at) { const float q = at / u; const int s = (int)std::lround(q * 4); return s & 3; };
    float drift[65] = {}; for (int b = 1; b < 65; ++b) drift[b] = std::clamp(drift[b - 1] + (d.next() - .5f) * feel.loose, -feel.loose * .5f, feel.loose * .5f);
    auto lean = [&](float at, float vel) { const int q = place(at); return ((q == 0 ? 0 : q == 2 ? feel.late * .5f : feel.late) * (vel > .8f ? .4f : 1.f) + (drift[std::min(64, unit(at))] + dice() * feel.loose * 1.3f) * h) * ms; };
    // A bar that plays again what was heard already gets a player's change; the first time in every eight bars it stays as written, and so does a bar with something of its own to say.
    const int whole = std::clamp((int)std::ceil(bars - .01f), 1, 64); uint32_t look[64] = {}; for (int i = 0; i < n; ++i) { const int b = std::clamp(unit(out[i].at), 0, 63); look[b] += chopHash((uint32_t)std::lround((out[i].at - b * bar) / u * 12), (uint32_t)out[i].key, 5, 409); }
    auto again = [&](int b) { if ((pass * (long)whole + b) % 8 >= whole) return true; for (int c = 0; c < b; ++c) if (look[c] == look[std::min(b, 63)]) return true; return false; };

    if (info.role == 1) { // chords
        const ChopStrum style = chopStrumOf(info.genre, info.sub); static thread_local ChopNote in[kChopMost]; std::copy(out, out + n, in); const int count = n; n = 0;
        struct Hit { float at, len, vel; uint32_t pcs; int root, top, notes, first; }; static thread_local Hit hit[256]; int m = 0; bool six = false;
        for (int i = 0; i < count && m < 256;) { int j = i; Hit x{in[i].at, 0, 0, 0, 0, 0, 0, i}; int low = 999; for (; j < count && in[j].at - in[i].at < .1f; ++j) { x.len = std::max(x.len, in[j].len); x.vel += in[j].vel; low = std::min(low, (int)in[j].key); x.top = std::max(x.top, (int)in[j].key); }
            for (int q = i; q < j; ++q) x.pcs |= 1u << (in[q].key - low) % 12; x.notes = j - i; x.vel /= x.notes; const int up = chopChordRoot(x.pcs); x.root = (low + up) % 12; x.pcs = chopFrom12(x.pcs, up); six |= (std::lround(x.at / u * 4) & 1) != 0; hit[m++] = x; i = j; }
        const float grid = (six || (style.dead > .25f && info.bpm < 132) ? .25f : .5f) * u; auto step = [&](float at) { return (int)std::lround(at / grid); };
        ChopShape shape; uint32_t held = 0; int heldRoot = -1, heldTop = 0; bool heldStab = false;
        auto stroke = [&](float at, float len, float vel, bool up, int strings, int kind, int stagger, bool cut) { // the strings of the shape that this stroke reaches: a stroke up meets the high ones, a light one down the low ones
            if (at > end - .04f * u) return; int s0 = 0, s1 = 5, have = 0; for (int s = 0; s < 6; ++s) have += shape.fret[s] >= 0; const int leave = std::max(0, have - strings); for (int k = 0, s = up ? 0 : 5; k < leave && s >= 0 && s < 6; s += up ? 1 : -1) if (shape.fret[s] >= 0) { ++k; if (up) s0 = s + 1; else s1 = s - 1; }
            const float t = std::max(0.f, at + (at > .04f * u ? lean(at, vel) : 0.f)); const float v = std::clamp(vel * (1 + dice() * .16f * h), .08f, 1.f), lift = len + dice() * 14 * h * ms;
            for (int s = s0; s <= s1; ++s) if (shape.fret[s] >= 0 && n < most) { ChopNote x{t, std::max(.05f * u, lift + (cut ? d.next() * 20 * h * ms : 0)), 0, 0, std::clamp(v * (1 + (d.next() - .5f) * .14f * h), .06f, 1.f)}; x.key = (int16_t)(neck.open[s] + shape.fret[s]); x.str = (uint8_t)(s + 1); x.how = how(kind, kind == kPlayChk ? 3 : 0, stagger); x.endBy = cut ? 2 : 1; out[n++] = x; } };
        // no two bars the same: in the second of four a stroke is doubled, in the third a weak one is left out and the chord before it rings, in the fourth the hand leads back to the top
        enum { kAsIs, kDouble, kOut, kLead }; static thread_local uint8_t plan[256]; std::fill(plan, plan + 256, (uint8_t)kAsIs);
        for (int a = 0; a < m;) { const int b = unit(hit[a].at), g = four(b); int z = a, many = 0; while (z < m && unit(hit[z].at) == b) many += hit[z++].notes > 1; ChopDice e{chopHash(seed, (uint32_t)index, (uint32_t)((pass * (long)bars + b) >> 2), 421 + (uint32_t)g)}; e.next(); int pick = -1, seen = 0;
            if (g && many) for (int i = a; i < z; ++i) { if (hit[i].notes < 2) continue; const float gap = (i + 1 < m ? hit[i + 1].at : end + hit[0].at) - hit[i].at; if (g == 1 ? gap >= .49f * u && gap < 1.9f * u : g == 2 ? i > a && many > 3 && place(hit[i].at) != 0 && again(b) : i == z - 1 && gap >= .49f * u && gap < 1.9f * u) if (e.next() * ++seen < 1) pick = i; }
            if (pick >= 0 && g != 2) { const float gap = (pick + 1 < m ? hit[pick + 1].at : end + hit[0].at) - hit[pick].at; if (gap - std::max(grid, std::round(.5f * gap / grid) * grid) < .2f * u) pick = -1; } if (pick >= 0) plan[pick] = (uint8_t)(g == 1 ? kDouble : g == 2 ? kOut : kLead); a = z; }
        for (int e = 0; e < m; ++e) { if (plan[e] == kOut) continue; const Hit& x = hit[e]; int f = e + 1; while (f < m && plan[f] == kOut) ++f; const float next = f < m ? hit[f].at : end + hit[0].at, gap = next - x.at; const bool stab = x.len < .6f * gap || x.len <= .34f * u, slow = info.genre == 6 && info.sub == 3; const int g = four(unit(x.at)), q = place(x.at);
            if (x.notes < 2) { ChopNote y = in[x.first]; int str = neck.stringFor(y.key); if (str < 0) continue; y.str = (uint8_t)(str + 1); y.how = how(kPlayPick); y.at = std::max(0.f, y.at + (y.at > .04f * u ? lean(y.at, y.vel) : 0.f)); y.vel = std::clamp(y.vel * (1 + dice() * .18f * h), .08f, 1.f); if (n < most) out[n++] = y; continue; } // a note alone is picked
            if (x.pcs != held || x.root != heldRoot || x.top != heldTop || stab != heldStab) { held = x.pcs; heldRoot = x.root; heldTop = x.top; heldStab = stab;
                const int want = std::min(neck.strings, stab ? std::min(style.strings, 4) : std::max(style.strings, 5)); const bool rooted = neck.six && want >= 5;
                shape = hot ? chopPowerShape(x.pcs, x.root, neck) : chopShapeFor(x.pcs, x.root, x.top, want, rooted, stab, shape.hand ? shape.hand : 5, neck); if (shape.cost > 1e8f) shape = chopShapeFor(x.pcs, x.root, x.top, std::min(neck.strings, 3), false, stab, 5, neck); }
            const bool up = (step(x.at) & 1) != 0 && !hot; const float weight = (q == 0 ? 1.f : q == 2 ? .92f : .84f) * (g == 1 && q == 0 ? .95f : 1.f); const int sweep = slow ? 3 : gap > 1.9f * u && info.bpm < 118 ? 2 : 1;
            stroke(x.at, stab ? x.len : (plan[e] == kDouble || plan[e] == kLead ? .5f * gap : gap) - (f < m && hit[f].pcs == x.pcs && hit[f].root == x.root ? 8 : 25 + 30 * d.next()) * h * ms, x.vel * weight, up, up ? 4 : 6, up ? kPlayUp : kPlayDown, sweep, stab);
            if (plan[e] == kDouble || plan[e] == kLead) { // the hand comes back up through the strings halfway; into the top of the next four bars twice, louder
                const float half = std::max(grid, std::round(.5f * gap / grid) * grid), left = gap - half; const bool two = plan[e] == kLead && left >= .49f * u; const float each = two ? .5f * left : left; const bool from = up != ((int)std::lround(half / grid) % 2 != 0);
                stroke(x.at + half, stab ? std::min(x.len, .8f * each) : each - 10 * h * ms, x.vel * (two ? .68f : .72f), hot ? false : from, 4, hot || !from ? kPlayDown : kPlayUp, 1, stab); if (two) stroke(x.at + half + each, stab ? std::min(x.len, .8f * each) : each - 20 * h * ms, x.vel * .82f, hot ? false : !from, 4, hot || from ? kPlayDown : kPlayUp, 1, stab); continue; }
            if (slow || hot) continue;
            if (!stab && gap > 1.9f * u && d.next() < style.fill + (g == 3 ? .5f : g == 0 ? 0.f : .25f)) { // a long chord is touched again: once or twice, softer, and more of it on the way into the next one
                struct Touch { int8_t at; int8_t up; float v; }; static const Touch way[5][3] = {{{4, 0, .72f}, {-1, 0, 0}, {-1, 0, 0}}, {{3, 1, .5f}, {4, 0, .7f}, {-1, 0, 0}}, {{4, 0, .7f}, {6, 0, .56f}, {7, 1, .5f}}, {{5, 1, .5f}, {6, 0, .66f}, {-1, 0, 0}}, {{3, 1, .52f}, {6, 0, .62f}, {7, 1, .54f}}}, two[3][3] = {{{3, 1, .5f}, {-1, 0, 0}, {-1, 0, 0}}, {{2, 0, .62f}, {3, 1, .5f}, {-1, 0, 0}}, {{2, 0, .6f}, {-1, 0, 0}, {-1, 0, 0}}};
                const bool long8 = gap > 3.9f * u; const auto& w = gap < 2.9f * u ? two[std::min(2, (int)(d.next() * 3))] : way[g == 3 ? 2 + 2 * (int)(d.next() < .5f) : (int)(d.next() * 4) & 3]; for (int b = 0; b * 4 * u < gap - 1.9f * u; ++b) for (const auto& z : w) /* z: eighths after the chord */ { const float at = x.at + b * 4 * u + z.at * .5f * u; if (z.at < 0 || at > next - .3f * u || (!long8 && z.at > 4)) continue; for (int i = 0; i < n; ++i) if (out[i].at < at - .02f * u && out[i].at + out[i].len > at && out[i].at > x.at - .1f * u) out[i].len = std::max(.05f * u, at - out[i].at); stroke(at, next - at - 12 * h * ms, x.vel * z.v, z.up != 0, z.up ? 3 : 4 + (int)(d.next() < .4f), z.up ? kPlayUp : kPlayDown, sweep, false); }
            } else if (stab && style.dead > 0) { // short chords: the hand keeps moving and brushes the damped strings in between
                const int a = step(x.at) + 1, z = step(next); for (int s = a; s < z; ++s) { const float at = s * grid + (s & 1 ? std::max(0.f, x.at - step(x.at) * grid) : 0); if (at < x.at + x.len - .02f * u || d.next() > style.dead + (s == z - 1 ? .15f : 0) - (g == 0 ? .1f : 0)) continue; stroke(at, .1f * u, .5f * x.vel * (s & 1 ? .85f : 1.f), (s & 1) != 0, 3, kPlayChk, 1, true); }
            } }
    } else if (info.role == 3) { // an arpeggio: every bar one shape, its strings ring on
        const int count = n; int i = 0; static thread_local int8_t on[kChopMost]; static thread_local int16_t cut[kChopMost]; int before[8] = {}, had = 0, hand = 5;
        while (i < count) { const int b = unit(out[i].at); int j = i, keys[24], m = 0; for (; j < count && unit(out[j].at) == b; ++j) { bool have = false; for (int q = 0; q < m; ++q) have |= keys[q] == out[j].key; if (!have && m < 24) keys[m++] = out[j].key; } std::sort(keys, keys + m);
            bool same = m == had; for (int q = 0; q < m && q < 8 && same; ++q) same = keys[q] == before[q];
            int8_t str[24]; { // each key a string of its own as far as it goes, neighbours in the scale share one (they shouldn't ring together), the hand where it was
                float least = 1e9f; for (int p = 0; p <= 14; ++p) { float cost[6]; int8_t way[24][6]; std::fill(cost, cost + 6, 0.f); bool ok = true;
                    for (int q = 0; q < m && ok; ++q) { float now[6]; ok = false; for (int s = 0; s < 6; ++s) { now[s] = 1e9f; if (s >= neck.strings) continue; const int f = keys[q] - neck.open[s]; if (f < 0 || f > neck.frets) continue; float c = f == 0 ? .2f : f < p ? 1.f * (p - f) : f > p + 3 ? 1.f * (f - p - 3) : 0; 
                            float b0 = q ? 1e9f : 0; int w = 0; if (q) for (int r = 0; r < neck.strings; ++r) { if (cost[r] > 1e8f) continue; const int step = keys[q] - keys[q - 1]; const float t = cost[r] + (r == s ? step <= 2 ? .3f : 2.5f : (neck.six && r > s ? 3.f : 0) + (step <= 2 ? .9f : 0) + .15f * std::max(0, std::abs(s - r) - 1)); if (t < b0) { b0 = t; w = r; } } now[s] = b0 + c; way[q][s] = (int8_t)w; ok |= now[s] < 1e8f; } std::copy(now, now + 6, cost); }
                    if (!ok) continue; int s = 0; for (int r = 1; r < 6; ++r) if (cost[r] < cost[s]) s = r; const float c = cost[s] + .1f * std::abs(p - hand) + .05f * std::max(0, p - 9); if (c < least) { least = c; hand = p; for (int q = m - 1; q >= 0; --q) { str[q] = (int8_t)s; s = way[q][s]; } } }
                if (least > 1e8f) for (int q = 0; q < m; ++q) str[q] = (int8_t)std::max(0, neck.stringFor(keys[q])); }
            for (int q = i; q < j; ++q) { int w = 0; while (w < m - 1 && keys[w] != out[q].key) ++w; on[q] = str[w]; cut[q] = 0; } if (!same && i > 0) for (int q = 0; q < i; ++q) if (!cut[q]) cut[q] = (int16_t)i; // the hand moves: what rang from the bar before stops there
            had = std::min(m, 8); for (int q = 0; q < had; ++q) before[q] = keys[q]; if (m > 8) had = 99; i = j; }
        static thread_local float was[kChopMost]; for (int q = 0; q < count; ++q) was[q] = out[q].at;
        for (int q = 0; q + 1 < count; ++q) { if (was[q + 1] - was[q] > .02f) continue; const int f0 = out[q].key - neck.open[on[q]], f1 = out[q + 1].key - neck.open[on[q + 1]]; if (!f0 || !f1 || std::abs(f0 - f1) <= 4) continue; // two notes at once lie under one hand
            for (int s = 0; s < neck.strings; ++s) { const int f = out[q].key - neck.open[s]; if (s != on[q + 1] && f > 0 && f <= neck.frets && std::abs(f - f1) <= 4) { on[q] = (int8_t)s; break; } } }
        for (int q = 0; q < count; ++q) { ChopNote& x = out[q]; const int s = on[q], b = unit(was[q]), g = four(b), pl = place(was[q]); const bool thumb = neck.six ? s < 3 : s < 1, top = s == neck.strings - 1; x.str = (uint8_t)(s + 1);
            const float w = (thumb ? .95f : s == 3 ? .84f : top ? 1.f : .9f) * (pl == 0 ? 1.06f : pl == 2 ? .96f : .88f) * (g == 1 && pl == 0 && std::lround(was[q] / u) % 4 == 2 ? 1.12f : 1.f); x.vel = std::clamp(x.vel * w * (1 + dice() * .2f * h), .08f, 1.f); x.how = how(kPlayPick, hot ? 1 : 0, !fingers && (std::lround(was[q] / u * 4) & 1) ? 2 : 0);
            if (was[q] > .04f * u) x.at = std::max(0.f, x.at + lean(was[q], x.vel) + (fingers ? thumb ? -2.f : 2 * d.next() : 0) * h * ms);
            if (hot) { x.endBy = 2; continue; } // through a driven amp strings that ring together are only noise: under the palm, as short as written
            int nx = -1; for (int r = q + 1; r < count; ++r) if (on[r] == s && was[r] > was[q] + .02f) { nx = r; break; } float stop = std::min(was[q] + 6 * u, end + was[0]); x.endBy = 5; if (nx >= 0 && was[nx] < stop) { stop = was[nx] - (8 + 22 * d.next()) * h * ms; x.endBy = 1; } if (cut[q] && was[cut[q]] - 30 * h * ms < stop) { stop = was[cut[q]] - (10 + 40 * d.next()) * h * ms; x.endBy = 2; }
            x.len = std::max(.06f * u, std::max(stop - x.at, .5f * x.len)); }
        // four bars are not four times the same bar: in the second and the fourth two strings are taken together, and a slow arpeggio gets a softer note or two in between; in the third a weak note is let go
        auto add = [&](int from, float at, float v, int side) { if (n >= most || at > end - .04f * u) return; ChopNote y = out[from]; y.at = std::max(0.f, at); y.vel = v; y.how = how(kPlayPick, 0, side); y.endBy = 5; y.len = 4 * u; for (int q = 0; q < n; ++q) if (out[q].str == y.str) { if (out[q].at < y.at && out[q].at + out[q].len > y.at) { out[q].len = std::max(.05f * u, y.at - out[q].at); out[q].endBy = 1; } if (out[q].at >= y.at && out[q].at < y.at + y.len) { y.len = std::max(.05f * u, out[q].at - y.at); y.endBy = 1; } } y.len = std::min(y.len, std::max(.05f * u, end + was[0] - y.at)); out[n++] = y; };
        for (int b = 0; b * bar < end - .01f; ++b) { const int g = four(b); if (g == 0 || !again(b)) continue; ChopDice e{chopHash(seed, (uint32_t)index, (uint32_t)((pass * (long)bars + b) >> 2), 411 + (uint32_t)g)}; e.next(); int pick = -1, seen = 0, low = -1, last = -1, many = 0; for (int q = 0; q < count; ++q) if (unit(was[q]) == b) { last = q; ++many; if (low < 0 || out[q].key < out[low].key) low = q; const int pl = place(was[q]); if (was[q] > b * bar + .9f * u && (g == 2 ? pl != 0 : pl == 0) && e.next() * ++seen < 1) pick = q; }
            if (g != 2 && many && many <= 9) for (int q = g == 3 ? std::max(0, last - (int)(many < 6)) : 0, had = 0; q <= last && had < 2; ++q) { // the hand fills the space: a string of the same shape that is neither the one before nor the one after
                if (unit(was[q]) != b) continue; const float next = q + 1 < count ? was[q + 1] : end + was[0], room = next - was[q]; if (room < .49f * u || room > 2.1f * u || (g == 1 && (q == last || e.next() < .55f))) continue; int from = -1; for (int r = q; r >= 0 && r > q - 6; --r) if (on[r] != on[q] && (q + 1 >= count || on[r] != on[q + 1])) { from = r; break; } for (int r = q + 1; from < 0 && r < std::min(count, q + 6); ++r) if (on[r] != on[q] && r != q + 1 && on[r] != on[std::min(count - 1, q + 1)]) from = r;
                if (from < 0) continue; const float at = was[q] + .5f * room; add(from, at + lean(at, .5f), std::clamp(.66f * out[q].vel, .1f, 1.f), fingers ? 0 : 2); ++had; }
            if (pick < 0 || seen < 2 || low < 0) continue; if (g == 2) { if (many > 4) out[pick].vel = -1; } else if (const int f0 = out[low].key - neck.open[on[low]], f1 = out[pick].key - neck.open[on[pick]]; on[low] != on[pick] && std::fabs(was[low] - was[pick]) > .3f * u && (!f0 || !f1 || std::abs(f0 - f1) <= 4)) add(low, out[pick].at - (fingers ? 2 + 4 * d.next() : 6) * ms, out[pick].vel * .82f, 0); }
        int k = 0; for (int q = 0; q < n; ++q) if (out[q].vel >= 0) out[k++] = out[q]; n = k;
    } else if (info.role == 2) { // a melody: one line, in one place on the neck
        { // no two times the same, where a bar is heard again: in the second of four a note comes early, in the third a weak one is let go or a long one is picked twice, in the fourth two quick steps lead into what follows
            auto stepped = [&](const ChopNote& x, int by) { ChopNote y = x; y.deg = (int8_t)std::clamp(x.deg + by, -24, 39); y.alt = 0; y.key = (int16_t)(x.key + chopSemis(y.deg, scale, 0) - chopSemis(x.deg, scale, x.alt)); return y; };
            const int count = n; for (int b = 0; b * bar < end - .01f; ++b) { const int g = four(b); if (!g || !again(b)) continue; ChopDice e{chopHash(seed, (uint32_t)index, (uint32_t)((pass * (long)bars + b) >> 2), 431 + (uint32_t)g)}; e.next(); int pick = -1, seen = 0, weak = -1, weaks = 0, longest = -1, many = 0, last = -1;
                for (int i = 0; i < count; ++i) { if (unit(out[i].at) != b || out[i].vel < 0) continue; const float room = i ? out[i].at - out[i - 1].at : 0, after = (i + 1 < count ? out[i + 1].at : end + out[0].at) - out[i].at; ++many; last = i; if (longest < 0 || out[i].len > out[longest].len) longest = i; if (i && place(out[i].at) != 0 && out[i].at > b * bar + .9f * u && e.next() * ++weaks < 1) weak = i;
                    if (g == 1 ? i > 0 && place(out[i].at) == 0 && out[i].at > b * bar + .5f * u && room > .74f * u : g == 3 && after > .99f * u && out[i].at > b * bar + 1.9f * u) if (e.next() * ++seen < 1 || g == 3) pick = i; }
                if (g == 2 || (g == 1 && pick < 0)) { // one weak note less, and the one before it rings on
                    if (many > 4 && weak > 0) { ChopNote& w = out[weak - 1]; if (w.vel > 0) w.len = std::max(w.len, std::min(out[weak].at + out[weak].len - w.at, 2 * u)); out[weak].vel = -1; }
                    else if (longest >= 0 && out[longest].len > 1.4f * u && n < most) { ChopNote y = out[longest]; const float half = std::floor(y.len / u + .02f) * .5f * u; y.at += half; y.len -= half; y.vel *= .74f; out[longest].len = half; out[n++] = y; }
                    continue; }
                if (g == 3 && pick < 0 && many > 4 && last > 1) { // a line without a gap: its last two notes step into the first of what follows
                    const ChopNote to = last + 1 < count ? out[last + 1] : out[0]; const int side = out[last - 2].key <= to.key ? -1 : 1; for (int q = 0; q < 2; ++q) { ChopNote& w = out[last - 1 + q]; const ChopNote y = stepped(to, side * (2 - q)); if (std::abs(y.key - out[last - 2].key) < 13) { w.deg = y.deg; w.alt = 0; w.key = (int16_t)neck.inside(y.key); } } continue; }
                if (pick < 0) continue; ChopNote& x = out[pick];
                if (g == 1) { const float early = out[pick].at - out[pick - 1].at > 1.4f * u ? .5f * u : .25f * u; x.at -= early; x.len += early; ChopNote& w = out[pick - 1]; w.len = std::min(w.len, x.at - w.at); }
                else if (n + 2 <= most) { const ChopNote& to = pick + 1 < count ? out[pick + 1] : out[0]; const float at = pick + 1 < count ? to.at : end + out[0].at, q = info.bpm > 118 ? .5f * u : .25f * u; if (at - 2 * q - x.at < .4f * u || at - q >= end) continue; const int side = e.next() < (x.key < to.key ? .8f : .3f) ? -1 : 1; ChopNote a = stepped(to, 2 * side), c = stepped(to, side); a.key = (int16_t)neck.inside(a.key); c.key = (int16_t)neck.inside(c.key); a.at = at - 2 * q; c.at = at - q; a.len = q; c.len = q; a.vel = .8f * x.vel; c.vel = .86f * x.vel; x.len = std::min(x.len, a.at - x.at); out[n++] = a; out[n++] = c; } }
            int k = 0; for (int q = 0; q < n; ++q) if (out[q].vel >= 0) out[k++] = out[q]; n = k; std::stable_sort(out, out + n, [](const ChopNote& a, const ChopNote& b) { return a.at < b.at; }); }
        static thread_local int8_t way[kChopMost][6]; float cost[6]; int8_t on[kChopMost]; const int S = std::min(neck.strings, 6);
        for (int i = 0; i < n; ++i) { float now[6]; for (int s = 0; s < 6; ++s) { now[s] = 1e9f; way[i][s] = 0; const int f = s < S ? out[i].key - neck.open[s] : -1; if (f < 0 || f > neck.frets) continue; const float c = .05f * std::max(0, f - 13) + (f == 0 ? .5f : f < 3 ? .1f * (3 - f) : 0); if (!i) { now[s] = c; continue; }
                for (int r = 0; r < S; ++r) { if (cost[r] > 1e8f) continue; const int f0 = out[i - 1].key - neck.open[r], move = f && f0 ? std::abs(f - f0) : 0, step = std::abs(out[i].key - out[i - 1].key); const float t = cost[r] + c + .35f * std::max(0, move - 3) + .1f * std::max(0, std::abs(s - r) - 1) + (r != s && step <= 2 && step > 0 ? .3f : 0); if (t < now[s]) { now[s] = t; way[i][s] = (int8_t)r; } } }
            std::copy(now, now + 6, cost); }
        int s = 0; for (int r = 1; r < 6; ++r) if (cost[r] < cost[s]) s = r; for (int i = n - 1; i >= 0; --i) { on[i] = (int8_t)s; s = way[i][s]; }
        static thread_local float was[kChopMost]; for (int i = 0; i < n; ++i) was[i] = out[i].at; int row = 0, sung[17] = {}; for (int& q : sung) q = -1;
        for (int i = 0; i < n; ++i) { const int k = std::min(16, unit(was[i]) / 4); if (out[i].len > 1.1f * u && (sung[k] < 0 || out[i].len > out[sung[k]].len)) sung[k] = i; } // at most one note in four bars, the longest, gets a vibrato
        for (int i = 0; i < n; ++i) { ChopNote& x = out[i]; const int pl = place(was[i]); const bool joined = i > 0 && was[i - 1] + out[i - 1].len > was[i] - .12f * u; const int jump = i ? std::abs(x.key - out[i - 1].key) : 99; x.str = (uint8_t)(on[i] + 1); const float gap = (i + 1 < n ? was[i + 1] : end + was[0]) - was[i];
            const bool peak = i > 0 && i + 1 < n && x.key > out[i - 1].key && x.key >= out[i + 1].key, last = gap > x.len + .4f * u;
            const bool legato = joined && on[i] == on[i - 1] && jump >= 1 && jump <= 4 && was[i] - was[i - 1] < .55f * u && pl != 0 && row < 2 && d.next() < .55f; row = legato ? row + 1 : 0;
            const float w = (pl == 0 ? 1.f : pl == 2 ? .92f : .84f) * (peak ? 1.08f : 1.f) * (last ? .93f : 1.f) * (legato ? .86f : 1.f); x.vel = std::clamp(x.vel * w * (1 + dice() * .2f * h), .1f, 1.f);
            const int sing = std::min(16, unit(was[i]) / 4); const bool shake = sung[sing] == i && d.next() < .6f; x.how = how(legato ? kPlayHammer : kPlayPick, 0, (shake ? 1 : 0) | (!legato && !fingers && (std::lround(was[i] / u * 4) & 1) ? 2 : 0));
            if (was[i] > .04f * u) x.at = std::max(0.f, x.at + lean(was[i], x.vel) * (legato ? .5f : 1.f)); }
        for (int i = 0; i < n; ++i) { ChopNote& x = out[i]; if (i + 1 < n && was[i] + x.len > was[i + 1] - .12f * u) { const int k = chopKind(out[i + 1]); if (k == kPlayHammer) { x.len = out[i + 1].at - x.at + .03f * u; x.endBy = 0; } else { const float r = d.next(); x.len = std::max(.06f * u, out[i + 1].at - x.at - (6 + 34 * r * std::sqrt(r)) * h * ms); x.endBy = 1; } } else { x.len = std::max(.06f * u, x.len + dice() * 20 * h * ms); x.endBy = 2; } }
    } else for (int i = 0; i < n; ++i) { ChopNote& x = out[i]; const int s = neck.stringFor(x.key); if (s < 0) continue; x.str = (uint8_t)(s + 1); if (chopKind(x) == kPlayChk) { x.how = how(kPlayChk, 3, 1); continue; } x.how = how(kPlayPick, x.vel < .8f || hot ? 1 + (hot && x.vel < .8f) : 0, std::lround(x.at / u * 4) & 1 ? 2 : 0); } // a bass phrase on a guitar's low strings: the palm lies on the bridge, and the accents come out from under it
    std::stable_sort(out, out + n, [](const ChopNote& a, const ChopNote& b) { return a.at < b.at; });
    return n;
}
