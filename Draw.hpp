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
static_assert(sizeof(kStarts) / sizeof(*kStarts) == kNumbers + 4 + 1, "caption count");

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

/// @brief A 120-pixel column per encoder. All choices fit without scrolling.
inline void menu(const LfoBank& bank, const LfoCanvas& c)
{
    c.fill(c.context, 0, 0, 480, 222, 0);
    for (u32 i = 0; i < 4; ++i) {
        const u32 left = 7 + i * 120;
        const bool on = bank.enabled & (1u << i);
        const u8 text = on ? 198 : 99;
        const u8 highlight = on ? 220 : 110;
        const u32 selected = rowFor(bank, i);
        for (u32 row = 0; row < (bank.aux ? 2u : 6u); ++row) {
            const u32 y = 20 + row * 20;
            const u32 caption = bank.aux && row ? kAux : row;
            if (selected == row) {
                cursor(c, left, y, 105, highlight);
                label(c, left + 5, y, caption, on ? 20 : 10, highlight);
            } else {
                label(c, left + 5, y, caption, text, 0);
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
    if (!(bank.enabled & (bank.enabled - 1))) {
        return;
    }
    c.fill(c.context, 375, 193, 90, 24, 0);
    for (u32 i = 0; i < 4; ++i) {
        const u32 x = 377 + i * 22;
        if (i == bank.selected) {
            cursor(c, x, 195, 20, 255);
            label(c, x, 195, kNumbers + i, 20, 255);
        } else {
            label(c, x, 195, kNumbers + i, (bank.enabled & (1u << i)) ? 198 : 99, 0);
        }
    }
}
} // namespace lfo_bank
} // namespace extensions
} // namespace opxy
