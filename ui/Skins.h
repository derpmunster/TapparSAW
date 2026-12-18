// The three looks. Every colour the panel draws with comes from here.
#pragma once

struct Skin {
    const wchar_t* name;
    Color text, soft, off;            // main words, secondary words, unavailable
    Color accent, onAccent;           // orange, and words on top of it
    Color top, bottom;                // window background
    Color headA, headB, edge;         // header blade and its ground edge
    Color beamA, beamB;               // the two cutting edges behind the sections
    Color plate, plateLine, overlay;  // sections and the editors that open over them
    Color well, wellAlt, grid, line;  // dark areas, guides and outlines
    Color button, buttonHot, track;   // selectors, buttons, and the empty part of a knob or slider
    Color rimHot, rimA, rimB, capA, capB, pointer; // knobs and slider caps
    Color level;                      // output meter
    Color heat[3];                    // Morph picture, quiet to loud
    Color logo;                       // "Tappar"
};

static const Skin kSkins[] = {
    {L"Classic", {255, 255, 255, 255}, {255, 150, 178, 240}, {255, 96, 116, 170}, {255, 245, 126, 32}, {255, 6, 17, 56}, {255, 12, 37, 118}, {255, 6, 17, 56},
     {255, 22, 54, 150}, {255, 9, 26, 88}, {255, 196, 208, 228}, {8, 255, 255, 255}, {46, 120, 160, 255}, {150, 5, 14, 48}, {90, 120, 150, 230}, {252, 7, 20, 66},
     {255, 4, 11, 38}, {255, 11, 25, 76}, {60, 120, 150, 230}, {140, 150, 178, 240}, {255, 18, 42, 120}, {255, 34, 70, 180}, {255, 34, 52, 110},
     {255, 255, 255, 255}, {255, 196, 208, 228}, {255, 92, 108, 142}, {255, 30, 52, 122}, {255, 10, 22, 66}, {255, 255, 255, 255}, {255, 150, 178, 240},
     {{255, 4, 11, 38}, {255, 26, 62, 168}, {255, 255, 140, 40}}, {255, 255, 255, 255}},
    {L"Dark", {255, 236, 238, 242}, {255, 158, 165, 178}, {255, 98, 104, 116}, {255, 245, 126, 32}, {255, 18, 19, 22}, {255, 28, 30, 35}, {255, 14, 15, 18},
     {255, 40, 43, 50}, {255, 24, 26, 31}, {255, 132, 140, 154}, {4, 255, 255, 255}, {20, 110, 140, 220}, {170, 10, 11, 13}, {80, 130, 138, 155}, {253, 20, 21, 25},
     {255, 8, 9, 11}, {255, 24, 26, 31}, {60, 130, 138, 155}, {130, 130, 138, 155}, {255, 42, 45, 53}, {255, 66, 71, 83}, {255, 50, 54, 63},
     {255, 255, 255, 255}, {255, 150, 156, 168}, {255, 62, 66, 76}, {255, 46, 49, 57}, {255, 22, 24, 28}, {255, 236, 238, 242}, {255, 92, 130, 220},
     {{255, 8, 9, 11}, {255, 44, 62, 112}, {255, 255, 140, 40}}, {255, 236, 238, 242}},
    {L"Light", {255, 12, 30, 92}, {255, 62, 82, 138}, {255, 138, 150, 180}, {255, 240, 112, 16}, {255, 10, 24, 76}, {255, 244, 247, 252}, {255, 218, 226, 240},
     {255, 255, 255, 255}, {255, 232, 238, 248}, {255, 12, 37, 118}, {30, 255, 255, 255}, {70, 150, 178, 232}, {190, 255, 255, 255}, {120, 100, 124, 182}, {254, 248, 250, 254},
     {255, 226, 233, 245}, {255, 240, 244, 251}, {110, 120, 144, 196}, {170, 92, 116, 176}, {255, 255, 255, 255}, {255, 210, 222, 246}, {255, 190, 202, 226},
     {255, 12, 37, 118}, {255, 148, 162, 194}, {255, 98, 112, 148}, {255, 28, 56, 146}, {255, 12, 32, 100}, {255, 255, 255, 255}, {255, 40, 78, 190},
     {{255, 226, 233, 245}, {255, 120, 152, 222}, {255, 240, 112, 16}}, {255, 12, 37, 118}},
};
static constexpr int kNumSkins = 3;
static int gSkin = -1; // shared by every open window
static const Skin& skin() { if (gSkin < 0) gSkin = std::clamp(platform::setting("Skin", 0), 0, kNumSkins - 1); return kSkins[gSkin]; }
