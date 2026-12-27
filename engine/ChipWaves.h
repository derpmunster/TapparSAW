// The waves of old game machines (1.20): eight in 32 steps of 16 heights each, and two of one sine bending another. Drawn here, not taken from any game.
#pragma once
#include "WaveTable.h"

namespace engine {

constexpr int kChipWaves = 10;
inline const wchar_t* const kChipNames[kChipWaves] = {L"Step triangle", L"Step saw", L"Step organ", L"Step bell", L"Step bass", L"Step reed", L"Step voice", L"Step spike", L"FM bass", L"FM reed"};
inline Wave chipWave(int n) {
    const double turn = 6.283185307179586; Wave w;
    if (n >= 8) { for (int i = 0; i < kPoints; ++i) { const double x = turn * (i + .5) / kPoints; w[i] = (float)std::sin(x + (n == 8 ? 3.1 * std::sin(x) : 2.4 * std::sin(2 * x))); } return w; }
    static const float parts[8][8] = {{0}, {0}, {1, .7f, 0, .5f, 0, 0, 0, .3f}, {1, 0, 0, .55f, 0, 0, .35f}, {1, .55f, .3f, .1f}, {1, .1f, .6f, .1f, .35f, 0, .2f}, {.7f, .6f, .9f, .8f, .2f, 0, .15f, .2f}, {1, .95f, .9f, .85f, .8f, .7f, .6f, .5f}};
    double step[32], top = 1e-9;
    for (int k = 0; k < 32; ++k) { const double x = (k + .5) / 32; double y = 0; if (n == 0) y = k < 16 ? k / 7.5 - 1 : (31 - k) / 7.5 - 1; else if (n == 1) y = (k / 2) / 7.5 - 1; else for (int h = 0; h < 8; ++h) y += parts[n][h] * std::sin(turn * (h + 1) * x); step[k] = y; top = std::max(top, std::fabs(y)); }
    double middle = 0; for (double& y : step) { y = std::floor((y / top + 1) * 7.5 + .5) / 7.5 - 1; middle += y / 32; }
    for (int i = 0; i < kPoints; ++i) w[i] = (float)(step[i * 32 / kPoints] - middle);
    float peak = 0; for (float x : w) peak = std::max(peak, std::fabs(x)); if (peak > 1) for (float& x : w) x /= peak; return w;
}

} // namespace engine
