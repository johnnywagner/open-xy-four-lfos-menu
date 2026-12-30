/// @file
/// Four project-browser lists and a compact M4 indicator.
#pragma once
#include <opxy/extension/LfoPage.hpp>

#include "Labels.hpp"

namespace opxy {
namespace extensions {
namespace lfo_bank {
/// Stock instrument IDs in selector order, after the empty row.
constexpr u32 kTypes[] = {0, 1, 2, 3, 6};
/// Label indices following the six instrument rows.
constexpr u32 kAux = 6;
constexpr u32 kNumbers = 7; ///< Four fixed number cells, left to right.
constexpr u32 kTitles = kNumbers + 4; ///< Left-aligned column headings.
static_assert(sizeof(kStarts) / sizeof(*kStarts) == kTitles + 4 + 1, "caption count");

/// @return Row zero for empty, or the selected type's one-based row.
constexpr u32 rowFor(const LfoBank& bank, u32 slot)
{
    if (bank.assigned & (1u << slot)) {
        for (u32 i = 0; i < 5; ++i) {
            if (kTypes[i] == bank.type[slot]) {
                return i + 1;
            }
        }
    }
    return 0;
}

/// @brief Browser cursor, 20 pixels high with antialiased 2.5-pixel corners.
inline void cursor(const LfoCanvas& c, u32 x, u32 y, u32 width, u8 level)
{
    c.fill(c.context, x + 3, y, width - 6, 20, level);
    constexpr u32 kCoverage[] = {35, 196, 252};
    for (u32 i = 0; i < 3; ++i) {
        const u8 edge = u8((kCoverage[i] * level + 128) >> 8);
        for (u32 side = 0; side < 2; ++side) {
            const u32 col = side ? x + width - 1 - i : x + i;
            c.fill(c.context, col, y, 1, 1, edge);
            c.fill(c.context, col, y + 19, 1, 1, edge);
            c.fill(c.context, col, y + 1, 1, 18, level);
            if (!i) {
                const u8 corner = u8((196 * level + 128) >> 8);
                c.fill(c.context, col, y + 1, 1, 1, corner);
                c.fill(c.context, col, y + 18, 1, 1, corner);
            }
        }
    }
}

/// @brief Outline the dark encoder's selection with the stock one-pixel stroke.
inline void outline(const LfoCanvas& c, u32 x, u32 y, u8 level)
{
    cursor(c, x, y, 105, level);
    c.fill(c.context, x + 1, y + 1, 103, 18, 0);
    const u8 inner = u8((116 * level + 128) >> 8);
    for (u32 side = 0; side < 2; ++side) {
        const u32 col = x + (side ? 103 : 1);
        c.fill(c.context, col, y + 1, 1, 1, inner);
        c.fill(c.context, col, y + 18, 1, 1, inner);
    }
}

/// @brief Paint a caption over its known background using the display's column order.
inline void label(const LfoCanvas& c, u32 x, u32 y, u32 id, u8 ink, u8 paper)
{
    for (u32 j = kStarts[id]; j < kStarts[id + 1]; ++j) {
        const Span& s = kInk[j];
        const u32 a = s.alpha + (s.alpha >> 7);
        const u8 level = u8((ink * a + paper * (256 - a) + 128) >> 8);
        c.fill(c.context, x + s.x, y + s.y, 1, s.height, level);
    }
}

/// @brief Fixed 14-pixel power indicator. A filled circle means on, a ring means bypass.
/// @param c Menu canvas, already cleared to black.
/// @param x Left edge of the circle.
/// @param on Fill the center when enabled.
/// @param shift Brighten either symbol while the encoder controls power.
inline void powerIndicator(const LfoCanvas& c, u32 x, bool on, bool shift)
{
    // One quadrant from the center out. Coverage is sampled on a 16 by 16 grid.
    constexpr u8 kDisc[7][7] = {
        {255, 255, 255, 255, 255, 255, 217},
        {255, 255, 255, 255, 255, 255, 179},
        {255, 255, 255, 255, 255, 255, 101},
        {255, 255, 255, 255, 255, 224,   9},
        {255, 255, 255, 255, 245,  57,   0},
        {255, 255, 255, 224,  57,   0,   0},
        {217, 179, 101,   9,   0,   0,   0},
    };
    constexpr u8 kRingCenter[5][5] = {
        {0,  0,   0,   0,   8},
        {0,  0,   0,   0,  62},
        {0,  0,   0,   0, 174},
        {0,  0,   0, 115, 255},
        {8, 62, 174, 255, 245},
    };
    const u32 level = shift ? 255 : 104;
    for (u32 i = 0; i < 7; ++i) {
        for (u32 j = 0; j < 7; ++j) {
            const u32 coverage = !on && i < 5 && j < 5 ? kRingCenter[i][j] : kDisc[i][j];
            if (coverage) {
                const u8 ink = u8((level * coverage + 127) / 255);
                c.fill(c.context, x + 6 - i, 27 - j, 1, 1, ink);
                c.fill(c.context, x + 7 + i, 27 - j, 1, 1, ink);
                c.fill(c.context, x + 6 - i, 28 + j, 1, 1, ink);
                c.fill(c.context, x + 7 + i, 28 + j, 1, 1, ink);
            }
        }
    }
}

/// @brief A 120-pixel column per encoder. All choices fit without scrolling.
inline void menu(const LfoBank& bank, const LfoCanvas& c)
{
    // Outline, middle gray, light gray, white in hardware order.
    constexpr u8 kShade[] = {205, 75, 150, 205};
    c.fill(c.context, 0, 0, 480, 222, 0);
    for (u32 i = 0; i < 4; ++i) {
        const u32 left = 7 + i * 120;
        const bool on = bank.enabled & (1u << i);
        const u8 text = on ? 198 : 99;
        const u8 highlight = on ? kShade[i] : (kShade[i] + 1) / 2;
        label(c, left + 5, 20, kTitles + i, on ? 205 : 103, 0);
        if (bank.assigned & (1u << i)) {
            powerIndicator(c, left + 86, on, bank.shift);
        }
        const u32 selected = rowFor(bank, i);
        for (u32 row = 0; row < (bank.aux ? 2u : 6u); ++row) {
            const u32 y = 50 + row * 20;
            const u32 caption = bank.aux && row ? kAux : row;
            const u32 labelTop = y + (row ? 2 : 0);
            if (selected != row) {
                label(c, left + 5, labelTop, caption, text, 0);
            } else if (!i) {
                outline(c, left, y, highlight);
                label(c, left + 5, labelTop, caption, highlight, 0);
            } else {
                cursor(c, left, y, 105, highlight);
                const u8 ink = i == 1 ? (on ? 205 : 103) : (on ? 20 : 10);
                label(c, left + 5, labelTop, caption, ink, highlight);
            }
        }
    }
}

/// @brief Draw only in the lower right of the editor, or replace it with the full selector.
inline void draw(const LfoBank& bank, const LfoCanvas& c)
{
    if (bank.menu) {
        menu(bank, c);
        return;
    }
    if (!(bank.assigned & (bank.assigned - 1))) {
        return;
    }
    c.fill(c.context, 388, 193, 90, 24, 0);
    for (u32 i = 0; i < 4; ++i) {
        const u32 x = 390 + i * 22;
        if (i == bank.selected) {
            cursor(c, x, 195, 20, 255);
            label(c, x, 195, kNumbers + i, 20, 255);
        } else {
            const u32 bit = 1u << i;
            const u8 ink = (bank.enabled & bit) ? 198 : ((bank.assigned & bit) ? 110 : 50);
            label(c, x, 195, kNumbers + i, ink, 0);
        }
    }
}
} // namespace lfo_bank
} // namespace extensions
} // namespace opxy
