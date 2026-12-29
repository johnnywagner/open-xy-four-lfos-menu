/// @file
/// Four columns centered under the encoders and a compact counter over M4.
#pragma once
#include <opxy/extension/LfoPage.hpp>

#include "Letters.hpp"

namespace opxy {
namespace extensions {
namespace lfo_bank {
/// Stock instrument IDs in selector order, after the empty row.
constexpr u32 kTypes[] = {0, 1, 2, 3, 6};
/// Labels include the empty row. Aux has one fixed oscillator.
constexpr const char* kNames[] = {"-", "TREMOLO", "VALUE", "RANDOM", "ELEMENT", "DUCK"};
/// Slot numbers keep their physical order even in sparse banks.
constexpr const char* kDigits[] = {"1", "2", "3", "4"};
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

/// @brief Paint a centered round-cornered selection with a five-pixel radius.
inline void box(const LfoCanvas& c, u32 cx, u32 cy, u32 width, u32 height, u8 level)
{
    const u32 x = cx - width / 2;
    const u32 y = cy - height / 2;
    c.fill(c.context, x + 4, y, width - 8, height, level);
    constexpr u32 kInset[] = {3, 2, 1, 1};
    for (u32 i = 0; i < 4; ++i) {
        const u32 dy = kInset[i];
        c.fill(c.context, x + i, y + dy, 1, height - 2 * dy, level);
        c.fill(c.context, x + width - 1 - i, y + dy, 1, height - 2 * dy, level);
    }
}

/// @brief Center one short label. Merge adjacent pixels in each column into one fill.
inline void label(const LfoCanvas& c, u32 cx, u32 cy, const char* text, u8 ink, u8 paper = 0)
{
    u32 count = 0;
    while (text[count]) {
        ++count;
    }
    u32 x = cx - (12 * count - 2) / 2;
    const u8 colors[] = {paper, u8((paper * 2 + ink) / 3), u8((paper + ink * 2) / 3), ink};
    for (; *text; ++text, x += 12) {
        u32 index = 0;
        while (kAlphabet[index] && kAlphabet[index] != *text) {
            ++index;
        }
        if (!kAlphabet[index]) {
            continue;
        }
        for (u32 column = 0; column < 10; ++column) {
            u32 bits = kGlyphs[index][column];
            u32 y = cy - 7;
            while (bits) {
                const u32 shade = bits & 3;
                const u32 start = y;
                do {
                    bits >>= 2;
                    ++y;
                } while (bits && (bits & 3) == shade);
                if (shade) {
                    c.fill(c.context, x + column, start, 1, y - start, colors[shade]);
                }
            }
        }
    }
}

/// @brief Top row is always the dash. A bypassed column keeps its highlighted type.
inline void menu(const LfoBank& bank, const LfoCanvas& c)
{
    c.fill(c.context, 0, 0, 480, 222, 0);
    for (u32 i = 0; i < 4; ++i) {
        const u32 cx = 60 + i * 120;
        const bool on = bank.enabled & (1u << i);
        const u8 bright = on ? 255 : 108;
        const u8 mid = on ? 160 : 64;
        if (i) {
            c.fill(c.context, cx - 60, 9, 1, 204, 40);
        }
        label(c, cx - 10, 18, "LFO", bright);
        label(c, cx + 20, 18, kDigits[i], bright);
        c.fill(c.context, cx - 50, 34, 100, 1, on ? 86 : 40);
        const u32 selected = rowFor(bank, i);
        for (u32 r = 0; r < (bank.aux ? 2u : 6u); ++r) {
            const u32 y = 53 + 30 * r;
            const char* name = bank.aux && r ? "AUX" : kNames[r];
            if (r == selected) {
                box(c, cx, y, 104, 26, bright);
                label(c, cx, y, name, 0, bright);
            } else {
                label(c, cx, y, name, mid);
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
    c.fill(c.context, 375, 191, 90, 28, 0);
    for (u32 i = 0; i < 4; ++i) {
        const u32 x = 387 + i * 22;
        if (i == bank.selected) {
            box(c, x, 205, 20, 24, 255);
            label(c, x, 205, kDigits[i], 0, 255);
        } else {
            label(c, x, 205, kDigits[i], (bank.enabled & (1u << i)) ? 235 : 82);
        }
    }
}
} // namespace lfo_bank
} // namespace extensions
} // namespace opxy
