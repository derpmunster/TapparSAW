// The guitar performances measured (1.13): every phrase written as a performance, played through buildChopPass the way the engine
// plays it, counted per style and role. The numbers feed dev/LEDGER-113.md; the targets there come from measured playing.
//   g++ -std=c++17 -O2 -w -I. tools/perfmeas_113.cpp -o /tmp/perfmeas && /tmp/perfmeas [phrases.csv]
// Prints one row per style and role (means over its phrases) and, with a file name, one CSV row per phrase.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#include "engine/Chops.h"
using namespace engine;
static std::string shifted(const std::string& sig, int low) {  // the bar's signature with its strings counted from its lowest
    std::string out; size_t i = 0;
    while (i < sig.size()) { size_t e = sig.find(' ', i); std::string tok = sig.substr(i, e - i); size_t a = tok.find(':'), b = tok.find(':', a + 1);
        out += tok.substr(0, a + 1) + std::to_string(std::stoi(tok.substr(a + 1, b - a - 1)) - low) + tok.substr(b) + " "; i = e + 1; }
    return out; }
struct M { double rep2r = 0, alt = 0, notesBar = 0, sounding = 0, strHit = 0, full = 0, chk = 0, palm = 0, stagger = 0, velSpread = 0, empty = 0, same = 0, vib = 0, bend = 0, slide = 0, hammer = 0, harm = 0, endSpread = 0, push = 0, phrases = 0, restBetween = 0, climax = 0, rep2 = 0, open = 0, rise = 0, swing = 0, turn = 0, dbl = 0; int n = 0;
    int sameN = 0, rep2N = 0, rep2rN = 0, turnN = 0;
    M& operator+=(const M& o) { alt += o.alt; notesBar += o.notesBar; sounding += o.sounding; strHit += o.strHit; full += o.full; chk += o.chk; palm += o.palm; stagger += o.stagger; velSpread += o.velSpread; empty += o.empty; if (o.same >= 0) { same += o.same; ++sameN; } if (o.rep2r >= 0) { rep2r += o.rep2r; ++rep2rN; } if (o.rep2 >= 0) { rep2 += o.rep2; ++rep2N; } open += o.open; rise += o.rise; swing += o.swing; if (o.turn >= 0) { turn += o.turn; ++turnN; } vib += o.vib; bend += o.bend; slide += o.slide; hammer += o.hammer; harm += o.harm; dbl += o.dbl; endSpread += o.endSpread; push += o.push; phrases += o.phrases; restBetween += o.restBetween; climax += o.climax; ++n; return *this; } };
static const float kStag[4] = {26.7f, 7.65f, 35.7f, 76.5f}; // the stagger classes in ms at Strum .35 (six strings; class 2 was 17 before 1.13 cycle 7) (class 0 is the knob's sweep, 3 is the slow one scaled by .5 + Strum)
static M measure(int idx) {
    const ChopInfo& c = kChops[idx]; static ChopNote raw[kChopMost], out[kChopMost]; M m; const int nr = decodePlay(idx, raw, kChopMost), T = c.bars * 48; if (!nr) return m;
    const double msPerBeat = 60000. / c.bpm; const double per8 = 8. / c.bars;
    std::vector<char> snd(T, 0), slot(T / 3, 0); std::vector<std::string> bar(c.bars), barR(c.bars); std::vector<double> barVel(c.bars, 0); std::vector<int> barLow(c.bars, 9), barN(c.bars, 0); int opened = 0, fretted = 0;
    int notes = 0, strumEv = 0, strumStr = 0, chk = 0, palm = 0, playable = 0; double stag = 0, vs = 0, vs2 = 0; int vn = 0, vib = 0, bend = 0, slide = 0, ham = 0, harm = 0; double pushSum = 0; int pushN = 0; int altN = 0, altYes = 0; float lastPitch = -1; int dbl = 0;
    for (int k = 0; k < nr; ++k) {
        const ChopNote& x = raw[k]; const int kind = x.how & 7; const int b = std::min(c.bars - 1, (int)x.at / 48);
        if (kind != kPlayChk) { ++notes; for (int t = (int)x.at; t < std::min(T, (int)(x.at + x.len)); ++t) snd[t] = 1; vs += x.vel; vs2 += x.vel * x.vel; ++vn; barVel[b] += x.vel; ++barN[b]; if (x.str >= 1 && x.str <= 6) { opened += x.deg == 0; ++fretted; } }
        slot[std::min(T / 3 - 1, (int)x.at / 3)] = 1; bar[b] += std::to_string((int)x.at % 48) + ":" + std::to_string(x.str) + ":" + std::to_string(kind) + " "; barR[b] += std::to_string((int)x.at % 48) + ":" + std::to_string(kind) + " "; barLow[b] = std::min(barLow[b], (int)x.str);
        if (kind == kPlayPick || kind == kPlayDown || kind == kPlayUp) { ++playable; palm += ((x.how >> 3) & 3) > 0; }
        vib += kind == kPlayPick && ((x.how >> 5) & 1); bend += kind == kPlayBend; slide += kind == kPlaySlide; ham += kind == kPlayHammer; harm += kind == kPlayHarmonic;
        pushSum += x.push; ++pushN;
        if (kind == kPlayPick) for (int j = 0; j < k; ++j) if ((raw[j].how & 7) == kPlayPick && raw[j].str != x.str && std::fabs(raw[j].at - x.at) < .01f) { ++dbl; break; }  // a double stop: two picked strings at once (1.13 cycle 26)
        if (kind != kPlayChk && x.str >= 1 && x.str <= 6) { static const int kStd[6] = {40, 45, 50, 55, 59, 64}; const float pitch = kStd[x.str - 1] + x.deg; if (lastPitch >= 0 && pitch != lastPitch) { ++altN; const int d = ((int)std::fabs(pitch - lastPitch)) % 12; altYes += d == 5 || d == 7; } lastPitch = pitch; }  // the root-fifth alternation of a bass
        if (chopStrummed(x)) { bool first = true; int sc = 0; for (int j = 0; j < nr; ++j) if (std::fabs(raw[j].at - x.at) < .01f && chopStrummed(raw[j])) { ++sc; if (j < k) first = false; } if (first) { ++strumEv; strumStr += sc; m.full += sc >= 5 && kind != kPlayChk; chk += kind == kPlayChk; stag += kStag[(x.how >> 5) & 3]; } }
    }
    int rep2 = 0, rep2r = 0; for (int b = 2; b < c.bars; ++b) { rep2 += bar[b] == bar[b - 2] || shifted(bar[b], barLow[b]) == shifted(bar[b - 2], barLow[b - 2]); rep2r += barR[b] == barR[b - 2]; }  // 1.13 cycle 12: a two-bar pattern repeats the bar two back
    m.rep2 = c.bars > 3 ? 100. * rep2 / (c.bars - 2) : -1; m.rep2r = c.bars > 3 ? 100. * rep2r / (c.bars - 2) : -1; m.open = fretted ? 100. * opened / fretted : 0; { int fb = 0, lb = c.bars - 1; while (fb < lb && !barN[fb]) ++fb; while (lb > fb && !barN[lb]) --lb; m.rise = barN[fb] && barN[lb] && lb > fb ? 100. * (barVel[lb] / barN[lb] / (barVel[fb] / barN[fb]) - 1) : 0; }  // open strings among the sounded notes; the last bar's mean velocity over the first bar's
    m.swing = (3. + 2. * c.swing / 100) / (3. - 2. * c.swing / 100);  // the long eighth over the short one (Chops.h: every second eighth comes sw/100 of a third of the grid late)
    { int best = 0; if (c.bars >= 4) { std::vector<std::pair<float, float>> ns; for (int k = 0; k < nr; ++k) if ((raw[k].how & 7) != kPlayChk && raw[k].str >= 1 && raw[k].str <= 6 && raw[k].at >= (c.bars - 2) * 48 && raw[k].at < (c.bars - 1) * 48) { static const int kS[6] = {40, 45, 50, 55, 59, 64}; ns.push_back({raw[k].at, (float)(kS[raw[k].str - 1] + raw[k].deg)}); }
        std::sort(ns.begin(), ns.end()); std::vector<int> chain(ns.size(), 1); for (size_t i = 0; i < ns.size(); ++i) { for (size_t j = 0; j < i; ++j) if (ns[i].first > ns[j].first && ns[i].first <= ns[j].first + 13 && ns[i].second == ns[j].second - 1) chain[i] = std::max(chain[i], chain[j] + 1); best = std::max(best, chain[i]); } }
      m.turn = c.bars >= 4 ? (best >= 3 ? 100 : 0) : -1; }  // a turnaround: a chromatic walk-down of three notes or more in the second-last bar (phrases of four bars or more)
    int sn = 0; for (char s : snd) sn += s; int empty = 0; for (char s : slot) empty += !s; int same = 0; for (int b = 1; b < c.bars; ++b) same += bar[b] == bar[b - 1] || shifted(bar[b], barLow[b]) == shifted(bar[b - 1], barLow[b - 1]);  // the same rhythm on the same shape counts, moved to other strings (a riff moved by a fourth)
    m.notesBar = (double)notes / c.bars; m.sounding = 100. * sn / T; m.strHit = strumEv ? (double)strumStr / strumEv : 0; m.full = m.full / c.bars; m.chk = strumEv ? 100. * chk / strumEv : 0; m.palm = playable ? 100. * palm / playable : 0;
    m.stagger = strumEv ? stag / strumEv : 0; m.velSpread = vn > 1 ? 100. * std::sqrt(std::max(0., vs2 / vn - vs / vn * vs / vn)) / (vs / vn) : 0; m.empty = 100. * empty / (T / 3); m.same = c.bars > 2 ? 100. * same / (c.bars - 1) : -1; m.alt = altN ? 100. * altYes / altN : 0;  // one or two bars have no bar to repeat (the loop repeats them): left out of the average
    m.vib = vib * per8; m.bend = bend * per8; m.slide = slide * per8; m.hammer = ham * per8; m.harm = harm * per8; m.dbl = dbl * per8; m.push = pushN ? pushSum / pushN : 0;
    // phrases (leads): runs of sound split by rests of a beat or more; the climax: where the loudest bar falls, 0 = first bar, 1 = last
    int runs = 0, gap = 12; double gaps = 0; int gapN = 0; for (int t = 0; t < T; ++t) { if (snd[t]) { if (gap >= 12) { ++runs; if (t > 0) { gaps += gap / 12.; ++gapN; } } gap = 0; } else ++gap; }
    m.phrases = runs * per8; m.restBetween = gapN ? gaps / gapN : 0; int loud = 0; for (int b = 1; b < c.bars; ++b) if (barVel[b] > barVel[loud]) loud = b; m.climax = c.bars > 1 ? (double)loud / (c.bars - 1) : 0;
    // the ends of picked notes once the engine has played them: spread in ms around the written end
    ChopSettings s; s.on = 1; s.chop = idx; s.seed = 19; const int n = buildChopPass(s, 0, out, kChopMost, true, 9, .5f, true); double es = 0, es2 = 0; int en = 0;
    for (int i = 0; i < n; ++i) { const ChopNote& x = out[i]; if ((x.how & 7) != kPlayPick) continue; int best = -1; double bd = 1e9; for (int k = 0; k < nr; ++k) if (raw[k].str == x.str && (raw[k].how & 7) == kPlayPick) { const double d = std::fabs(raw[k].at / 12. - x.at); if (d < bd) { bd = d; best = k; } } if (best < 0 || bd > .5) continue;
        const double off = ((x.at + x.len) - (raw[best].at + raw[best].len) / 12.) * msPerBeat; es += off; es2 += off * off; ++en; }
    m.endSpread = en > 1 ? std::sqrt(std::max(0., es2 / en - es / en * es / en)) : 0;
    return m;
}
int main(int argc, char** argv) {
    FILE* csv = argc > 1 ? std::fopen(argv[1], "w") : nullptr; if (csv) std::fprintf(csv, "phrase,genre,style,role,bars,bpm,notes_bar,sounding,strings_hit,full_bar,chk,palm,stagger_ms,vel_spread,empty16,same_bars,vib8,bend8,slide8,hammer8,harm8,end_spread_ms,push_ms,phrases8,rest_beats,climax,alt_fifths,rep2_bars,rep2r_bars,open_pct,vel_rise_pct,swing_ratio,turnaround,double8\n");
    std::map<std::string, M> rows; std::map<std::string, M> roles;
    for (int i = 0; i < kNumChops; ++i) { const ChopInfo& c = kChops[i]; if (!c.play) continue; const M m = measure(i); if (!m.notesBar && !m.strHit) continue;
        const std::string style = kChopSubNames[c.genre][c.sub], role = kChopRoleNames[c.role]; rows[style + " / " + role] += m; roles[role] += m;
        if (csv) std::fprintf(csv, "%s,%s,%s,%s,%d,%d,%.2f,%.1f,%.2f,%.2f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.2f,%.2f,%.2f,%.2f,%.2f,%.1f,%.1f,%.2f,%.2f,%.2f,%.1f,%.1f,%.1f,%.1f,%.1f,%.2f,%.0f,%.2f\n", c.name, kChopGenreNames[c.genre], style.c_str(), role.c_str(), c.bars, c.bpm, m.notesBar, m.sounding, m.strHit, m.full, m.chk, m.palm, m.stagger, m.velSpread, m.empty, m.same, m.vib, m.bend, m.slide, m.hammer, m.harm, m.endSpread, m.push, m.phrases, m.restBetween, m.climax, m.alt, m.rep2, m.rep2r, m.open, m.rise, m.swing, m.turn, m.dbl); }
    auto print = [](const std::string& k, const M& m) { const double n = m.n; std::printf("%-24s %3d  %5.1f %5.0f%%  %4.2f %4.2f %4.0f%% %4.0f%%  %5.1f  %4.0f%%  %4.0f%% %4.0f%%  %4.1f %4.1f %4.1f %4.1f %4.1f  %5.1f %5.1f  %4.1f %4.1f %4.2f %4.0f%% %4.0f%% %4.0f%% %4.0f%% %+4.0f%% %4.2f %4.0f%% %4.1f\n", k.c_str(), m.n, m.notesBar / n, m.sounding / n, m.strHit / n, m.full / n, m.chk / n, m.palm / n, m.stagger / n, m.velSpread / n, m.empty / n, m.sameN ? m.same / m.sameN : 0, m.vib / n, m.bend / n, m.slide / n, m.hammer / n, m.harm / n, m.endSpread / n, m.push / n, m.phrases / n, m.restBetween / n, m.climax / n, m.alt / n, m.rep2N ? m.rep2 / m.rep2N : 0, m.rep2rN ? m.rep2r / m.rep2rN : 0, m.open / n, m.rise / n, m.swing / n, m.turnN ? m.turn / m.turnN : 0, m.dbl / n); };
    std::printf("%-24s %3s  %5s %5s   %4s %4s %4s  %4s  %5s  %4s   %4s %4s   %4s %4s %4s %4s %4s  %5s %5s  %4s %4s %4s %4s %4s %4s %4s %4s %4s %4s %4s\n", "style / role", "n", "n/bar", "sound", "s/hit", "full", "chk", "palm", "stag", "vel%", "mt16", "same", "vib", "bend", "slid", "ham", "harm", "endSD", "push", "phr8", "rest", "clmx", "alt", "rep2", "rep2r", "open", "rise", "swng", "turn", "dbl");
    for (auto& r : rows) print(r.first, r.second); std::printf("\n"); for (auto& r : roles) print("ALL / " + r.first, r.second);
    if (csv) std::fclose(csv);
}
