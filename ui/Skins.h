// The three looks, and the few sizes everything in the window is built from. A page takes its colours, type and spacing from here and
// makes none of its own. Each colour is named by its job (1.13).
#pragma once

struct Skin {
    const wchar_t* name;
    Color words, quiet, off;          // main words, labels and secondary words, what is unavailable now
    Color accent, onAccent;           // two jobs only: a value you set (always a line or a bar) and what is chosen (always filled, with these words on it)
    Color ground, band, edge;         // the page; the header and the foot; the one line under the header
    Color rule;                       // hairlines between groups
    Color well, wellAlt, grid;        // displays: their ground, their stripes, their guides
    Color field;                      // where a name is read or typed
    Color control, controlHot;        // buttons and selectors, and the same under the mouse
    Color track;                      // the empty part of a knob, slider or bar
    Color disc, discHot, pointer;     // knobs and slider caps
    Color lamp, warn;                 // a signal: something is at work, the output's level; and the output at its limit
    Color heat[3];                    // the Morph picture, quiet to loud
    Color logo;                       // "Tappar"
    Color key, keyWord, blackKey;     // the keyboard under the window
    Color family[5];                  // the character words: tone, grit, movement, space, touch (1.19). Each reads on every ground of its look, 5 to 1 at least
    Color pattern;                    // the mark of a sound that plays a pattern of its own (1.19)
};

static const Skin kSkins[] = {
    {L"Classic", {255, 255, 255, 255}, {255, 184, 202, 242}, {255, 128, 150, 210}, {255, 247, 130, 32}, {255, 8, 20, 64},
     {255, 16, 38, 107}, {255, 9, 22, 70}, {255, 255, 255, 255}, {255, 58, 84, 162}, {255, 6, 13, 44}, {255, 13, 26, 74}, {255, 34, 56, 124},
     {255, 6, 13, 44}, {255, 34, 64, 150}, {255, 48, 84, 186}, {255, 48, 76, 156}, {255, 40, 76, 172}, {255, 62, 102, 208}, {255, 255, 255, 255}, {255, 150, 200, 255}, {255, 255, 92, 84},
     {{255, 6, 13, 44}, {255, 44, 92, 208}, {255, 255, 255, 255}}, {255, 255, 255, 255}, {255, 240, 242, 247}, {255, 84, 92, 112}, {255, 22, 28, 48},
     {{255, 255, 222, 110}, {255, 255, 160, 132}, {255, 92, 222, 212}, {255, 140, 190, 255}, {255, 206, 178, 255}}, {255, 140, 232, 90}},
    {L"Dark", {255, 238, 240, 243}, {255, 184, 189, 199}, {255, 149, 156, 169}, {255, 247, 130, 32}, {255, 24, 24, 26},
     {255, 51, 55, 62}, {255, 36, 39, 44}, {255, 160, 167, 180}, {255, 86, 92, 104}, {255, 22, 23, 27}, {255, 35, 37, 43}, {255, 60, 64, 73},
     {255, 22, 23, 27}, {255, 71, 77, 88}, {255, 91, 98, 112}, {255, 75, 81, 93}, {255, 94, 102, 117}, {255, 118, 127, 145}, {255, 245, 246, 248}, {255, 150, 190, 235}, {255, 255, 92, 84},
     {{255, 20, 21, 25}, {255, 88, 116, 158}, {255, 245, 246, 248}}, {255, 238, 240, 243}, {255, 226, 228, 232}, {255, 84, 88, 98}, {255, 24, 25, 29},
     {{255, 255, 222, 110}, {255, 255, 160, 132}, {255, 92, 222, 212}, {255, 140, 190, 255}, {255, 206, 178, 255}}, {255, 140, 232, 90}},
    {L"Light", {255, 12, 28, 86}, {255, 62, 78, 128}, {255, 98, 111, 150}, {255, 190, 75, 0}, {255, 255, 255, 255},
     {255, 231, 236, 245}, {255, 255, 255, 255}, {255, 18, 42, 118}, {255, 170, 184, 214}, {255, 255, 255, 255}, {255, 240, 243, 249}, {255, 214, 222, 236},
     {255, 231, 236, 245}, {255, 202, 213, 235}, {255, 180, 196, 228}, {255, 190, 203, 230}, {255, 30, 60, 146}, {255, 50, 88, 190}, {255, 255, 255, 255}, {255, 40, 96, 200}, {255, 206, 24, 32},
     {{255, 255, 255, 255}, {255, 124, 160, 230}, {255, 12, 28, 86}}, {255, 18, 42, 118}, {255, 255, 255, 255}, {255, 92, 104, 138}, {255, 18, 32, 82},
     {{255, 120, 86, 0}, {255, 170, 48, 26}, {255, 0, 106, 100}, {255, 16, 80, 186}, {255, 108, 56, 172}}, {255, 36, 116, 0}},
};
static constexpr int kNumSkins = 3;
static int gSkin = -1; // shared by every open window
static const Skin& skin() { if (gSkin < 0) gSkin = std::clamp(platform::setting("Skin", 0), 0, kNumSkins - 1); return kSkins[gSkin]; }

// Type: five sizes. Small only inside displays and dense lists, Body for every label and button, Title for sections, Lead for the name of the sound, Figure for one number at a time.
namespace type {
static constexpr float Small = 11, Body = 13, Title = 15, Lead = 18, Figure = 22;
// How wide a line comes out, so a page can fit it before drawing: the Medium weight's own letter widths, in thousandths of the size (SemiBold is 1 % wider).
static const uint16_t kWide[95] = {212, 272, 411, 605, 537, 857, 637, 230, 303, 303, 475, 540, 263, 360, 264, 380, 540, 540, 540, 540, 540, 540, 540, 540, 540, 540, 278, 278, 540, 540, 540, 440, 808, 596, 595, 573, 617, 536, 515, 635, 644, 377, 481, 598, 465, 735, 645, 640, 568, 640, 592, 538, 521, 619, 570, 840, 578, 553, 534, 293, 380, 293, 540, 505, 540, 497, 535, 460, 535, 501, 314, 486, 525, 244, 245, 497, 260, 796, 525, 506, 535, 535, 347, 446, 328, 525, 464, 723, 477, 470, 440, 322, 323, 322, 540};
inline float width(const std::wstring& s, float size) { int n = 0; for (wchar_t c : s) n += c >= 32 && c < 127 ? kWide[c - 32] : c == 0xB7 ? 308 : c == 0x2026 ? 766 : 560; return n * size / 1000; }
}
