/// @file
/// Geometry shared by the four LFO selector columns.
#pragma once
#include <opxy/extension/LfoPage.hpp>

namespace opxy {
namespace extensions {
namespace lfo_bank {
constexpr u8 kOffWhite = 0xcd;      ///< Stock LFO foreground and lightest encoder fill.
constexpr u32 kVisibleRows = 9;     ///< Includes the empty choice when at the top.
constexpr u32 kDisplayHeight = 222; ///< Height of the M4 canvas in pixels.
constexpr u32 kRowHeight = 20;      ///< Vertical pitch in display pixels.
constexpr u32 kLabelWidth = 95;     ///< Five pixels of padding inside each 105 px cursor.

/// Display-only selection. A burst can cross several rows between refreshes.
/// Keep only the newest destination, at most two refreshes from the cursor.
struct CursorMotion {
    u32 shown = 0;
    u32 target = 0;

    /// @return A visible row. Single steps, reversals and the dash take effect immediately.
    u32 advance(u32 row)
    {
        const bool reversed = (shown < target && row < target) || (shown > target && row > target);
        target = row;
        if (!shown || !row || reversed) {
            shown = row;
        } else if (row > shown) {
            shown = row - shown > 3 ? row - 2 : shown + 1;
        } else if (row < shown) {
            shown = shown - row > 3 ? row + 2 : shown - 1;
        }
        return shown;
    }
};

/// Display-only motion for a selected name that doesn't fit. Hold both ends
/// for 32 display frames and move one pixel per frame between them.
struct LabelScroll {
    u32 row = 0;
    u32 frame = 0;

    /// @return Horizontal clipping offset for this column, in pixels.
    u32 offset(u32 selected, u32 width, bool pause)
    {
        if (selected != row || width <= kLabelWidth) {
            row = selected;
            frame = 0;
        }
        if (width <= kLabelWidth) {
            return 0;
        }
        constexpr u32 kHold = 32;
        const u32 travel = width - kLabelWidth;
        const u32 half = kHold + travel;
        const u32 t = frame < half ? frame : frame - half;
        const u32 distance = t < kHold ? 0 : t - kHold;
        const u32 x = frame < half ? distance : travel - distance;
        if (!pause && ++frame == 2 * half) {
            frame = 0;
        }
        return x;
    }
};

/// @brief A slice of a column, with no mutable scroll state between frames.
struct ListWindow {
    u32 first; ///< Index of the first item drawn.
    u32 count; ///< Number of items drawn.

    /// @return Row position with two pixels below a full list, or the stock inset for short lists.
    constexpr u32 rowY(u32 line) const
    {
        const u32 top = count == kVisibleRows ? kDisplayHeight - 2 - count * kRowHeight : 50;
        return top + line * kRowHeight;
    }
};

/// @param rows Total choices including the dash, at least one.
/// @param selected Selected index in [0, rows).
/// @return Keep the cursor near the middle, stopping at either list edge.
constexpr ListWindow listWindow(u32 rows, u32 selected)
{
    if (rows <= kVisibleRows) {
        return {0, rows};
    }
    const u32 middle = kVisibleRows / 2;
    const u32 first = selected > middle ? selected - middle : 0;
    const u32 last = rows - kVisibleRows;
    return {first < last ? first : last, kVisibleRows};
}

/// @brief Draw a two-pixel thumb in the gutter only for a list that overflows.
/// @param c Column canvas, including its current dimming.
/// @param x Left pixel of the track.
/// @param rows Total choices including the dash.
/// @param window Visible rows returned by listWindow for the same row count.
inline void scrollbar(const LfoCanvas& c, u32 x, u32 rows, ListWindow window)
{
    if (rows <= window.count) {
        return;
    }
    const u32 height = window.count * kRowHeight;
    const u32 scaled = height * window.count / rows;
    const u32 thumb = scaled < 4 ? 4 : scaled;
    const u32 offset = (height - thumb) * window.first / (rows - window.count);
    const u32 top = window.rowY(0);
    c.fill(c.context, x, top, 2, height, 50);
    c.fill(c.context, x, top + offset, 2, thumb, kOffWhite);
}
} // namespace lfo_bank
} // namespace extensions
} // namespace opxy
