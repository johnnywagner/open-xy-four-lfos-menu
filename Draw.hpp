/// @file
/// Four project-browser lists and a compact M4 indicator.
#pragma once
#include <opxy/extension/LfoPage.hpp>

#include "Feedback.hpp"
#include "Labels.hpp"
#include "List.hpp"
#include "Popup.hpp"

namespace opxy {
namespace extensions {
namespace lfo_bank {
constexpr u32 kNumberLeft = 450 - kNumberSize / 2; ///< Align native caption and page numbers.
constexpr u32 kTypeCount = sizeof(kTypes) / sizeof(*kTypes); ///< Instrument choices.
constexpr u32 kAux = 1 + kTypeCount;  ///< Aux caption after the dash and instrument types.
constexpr u32 kNumbers = kAux + 1;    ///< Four fixed number cells, top to bottom.
constexpr u32 kTitles = kNumbers + 4; ///< Left-aligned column headings.
static_assert(sizeof(kStarts) / sizeof(*kStarts) == kTitles + 4 + 1, "caption count");

/// The generator stores ink from left to right, without trailing whitespace.
constexpr u32 captionWidth(u32 id)
{
    return 1u + kInk[kStarts[id + 1] - 1].x;
}

/// Select the layout at compile time. Stock names need no scrolling state.
constexpr bool needsScrolling()
{
    for (u32 id = 1; id <= kTypeCount; ++id) {
        if (captionWidth(id) > kLabelWidth) {
            return true;
        }
    }
    return false;
}

/// Keep a common baseline even when a new name has a low descender.
constexpr u32 typeInset()
{
    u32 bottom = 0;
    for (u32 j = kStarts[1]; j < kStarts[kAux]; ++j) {
        const u32 end = kInk[j].y + kInk[j].height;
        bottom = bottom < end ? end : bottom;
    }
    return bottom > kRowHeight - 2 ? kRowHeight - bottom : 2;
}
constexpr bool kScrolling = needsScrolling();
constexpr u32 kInset = typeInset();

/// Display task only. The control callback never reads or writes the animation.
inline LabelScroll& motion(u32 slot)
{
    static LabelScroll columns[4]{};
    return columns[slot];
}

/// @return Total choices in a column, including the dash.
constexpr u32 rowCount(const LfoBank& bank)
{
    return bank.aux ? 2u : 1 + kTypeCount;
}

/// @return Row zero for empty, or the selected type's one-based row.
constexpr u32 rowFor(const LfoBank& bank, u32 slot)
{
    if (bank.assigned & (1u << slot)) {
        for (u32 i = 0; i < rowCount(bank) - 1; ++i) {
            if (kTypes[i] == bank.type[slot]) {
                return i + 1;
            }
        }
    }
    return 0;
}

/// @brief Browser cursor or editor number box with antialiased 2.5-pixel corners.
inline void cursor(const LfoCanvas& c, u32 x, u32 y, u32 width, u8 level, u32 height = kRowHeight)
{
    c.fill(c.context, x + 3, y, width - 6, height, level);
    constexpr u32 kCoverage[] = {35, 196, 252};
    for (u32 i = 0; i < 3; ++i) {
        const u8 edge = u8((kCoverage[i] * level + 128) >> 8);
        for (u32 side = 0; side < 2; ++side) {
            const u32 col = side ? x + width - 1 - i : x + i;
            c.fill(c.context, col, y, 1, 1, edge);
            c.fill(c.context, col, y + height - 1, 1, 1, edge);
            c.fill(c.context, col, y + 1, 1, height - 2, level);
            if (!i) {
                const u8 corner = u8((196 * level + 128) >> 8);
                c.fill(c.context, col, y + 1, 1, 1, corner);
                c.fill(c.context, col, y + height - 2, 1, 1, corner);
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

/// Visit only the visible vertical runs of a caption, in display column order.
template <typename Paint>
inline void caption(u32 id, u32 offset, Paint paint)
{
    for (u32 j = kStarts[id]; j < kStarts[id + 1]; ++j) {
        const Span& s = kInk[j];
        if constexpr (kScrolling) {
            if (s.x < offset) {
                continue;
            }
            if (s.x - offset >= kLabelWidth) {
                break;
            }
        }
        paint(s);
    }
}

/// @return Antialiased intensity over a known background.
constexpr u8 blend(u32 alpha, u32 ink, u32 paper)
{
    const u32 a = alpha + (alpha >> 7);
    return u8((ink * a + paper * (256 - a) + 128) >> 8);
}

/// @brief Paint a caption over its known background.
inline void label(const LfoCanvas& c, u32 x, u32 y, u32 id, u8 ink, u8 paper, u32 offset = 0)
{
    caption(id, offset, [&](const Span& s) {
        c.fill(c.context, x + s.x - offset, y + s.y, 1, s.height, blend(s.alpha, ink, paper));
    });
}

/// Dot fills use the display header's grayscale steps. Encoder 1 keeps a
/// light selection outline so the cursor remains visible against black.
constexpr u8 kEncoderShade[] = {50, 75, 150, kOffWhite};
constexpr u8 kShade[] = {kOffWhite, kEncoderShade[1], kEncoderShade[2], kEncoderShade[3]};
constexpr u8 kDarkInk = 20;  ///< Reversed text on a light selection.
constexpr u8 kListInk = 198; ///< Unselected type names use the softer browser text shade.
constexpr u32 kDashGain = 33; ///< Empty columns use the same level as Shift.

// The stock popup is centered at (240,110) on a 480 x 220 artboard.
// A 61 x 41 pixel stroke footprint gives each 120 px column the same center.
constexpr u32 kBoxTop = 90; ///< Top of the centered overlay, in pixels.
/// @return X origin of a centered 61-pixel overlay in the given column.
constexpr u32 boxLeft(u32 slot)
{
    return 120 * slot + 30;
}

/// Read-only lookup for the short return animation. The display canvas is write-only.
/// Zero means the underlying list is visible through the shaded interior.
struct OffInk {
    u8 pixels[61][41]{};

    constexpr OffInk()
    {
        for (const auto& s : kPopupFrame) {
            add(s);
        }
        for (const auto& s : kOffCaption) {
            add(s);
        }
    }

    constexpr void add(const Span& s)
    {
        for (u32 i = 0; i < s.height; ++i) {
            pixels[s.x][s.y + i] = s.alpha;
        }
    }
};
constexpr OffInk kOffInk{};

/// @return Remaining intensity of a menu pixel behind a fully visible badge.
constexpr u8 backdrop(u8 level)
{
    return u8((level * 35u + 50) / 100);
}

/// Scale coverage after drawing, so strokes, backgrounds and ink get the
/// same gain. Shift replaces the bypass gain, avoiding a second dimming pass.
struct Tone {
    const LfoCanvas& output;
    u32 gain;
    u32 overlay;
    u32 opacity = 100;
    /// @brief Scale one rectangle. Reduce only its intersection with the popup.
    static void write(void* p, u32 x, u32 y, u32 w, u32 h, u8 value)
    {
        const auto& t = *static_cast<Tone*>(p);
        const u8 ink = u8((value * t.gain + 50) / 100);
        const auto rect = [&](u32 left, u32 top, u32 right, u32 bottom, u8 shade) {
            if (left < right && top < bottom) {
                t.output.fill(t.output.context, left, top, right - left, bottom - top, shade);
            }
        };
        const u32 x1 = x + w, y1 = y + h;
        if (!t.overlay || x1 <= t.overlay || x >= t.overlay + 61 || y1 <= kBoxTop ||
            y >= kBoxTop + 41) {
            t.output.fill(t.output.context, x, y, w, h, ink);
            return;
        }
        const u32 a = x < t.overlay ? t.overlay : x, b = x1 > t.overlay + 61 ? t.overlay + 61 : x1;
        const u32 u = y < kBoxTop ? kBoxTop : y, v = y1 > kBoxTop + 41 ? kBoxTop + 41 : y1;
        rect(x, y, x1, u, ink);
        rect(x, v, x1, y1, ink);
        rect(x, u, a, v, ink);
        rect(b, u, x1, v, ink);
        const u8 dim = backdrop(ink);
        if (t.opacity == 100) {
            rect(a, u, b, v, dim);
            return;
        }
        // Blend each intersecting run with the finished popup, including its backdrop.
        // Group adjacent pixels along the physical column to keep fills bounded.
        for (u32 col = a; col < b; ++col) {
            const auto& mask = kOffInk.pixels[col - t.overlay];
            for (u32 row = u; row < v;) {
                const u8 mark = mask[row - kBoxTop];
                const u32 target = mark ? mark : dim;
                const u8 level = u8((ink * (100 - t.opacity) + target * t.opacity + 50) / 100);
                const u32 start = row++;
                while (row < v && mask[row - kBoxTop] == mark) {
                    ++row;
                }
                rect(col, start, col + 1, row, level);
            }
        }
    }
};
/// Preblend the five text styles at the three menu brightness levels. The
/// display task can send ordinary runs directly to the canvas in one call.
struct CaptionInk {
    u8 normal[256]{}, off[256]{}, dim[256]{};

    constexpr CaptionInk(u8 ink, u8 paper)
    {
        for (u32 i = 0; i < 256; ++i) {
            normal[i] = blend(i, ink, paper);
            off[i] = u8((normal[i] * 50 + 50) / 100);
            dim[i] = u8((normal[i] * kDashGain + 50) / 100);
        }
    }
};
constexpr CaptionInk kNames{kListInk, 0};
constexpr CaptionInk kSelected[] = {{kOffWhite, 0}, {kOffWhite, kShade[1]},
                                    {kDarkInk, kShade[2]}, {kDarkInk, kShade[3]}};

/// Only text overlapping a popup needs clipping and animated shading.
inline void menuLabel(Tone& tone, u32 x, u32 y, u32 id, const CaptionInk& ink, u32 offset = 0)
{
    const auto& c = tone.output;
    const u8* levels = tone.gain == 100 ? ink.normal : tone.gain == 50 ? ink.off : ink.dim;
    if (!tone.overlay || y + kRowHeight <= kBoxTop || y >= kBoxTop + 41) {
        caption(id, offset, [&](const Span& s) {
            c.fill(c.context, x + s.x - offset, y + s.y, 1, s.height, levels[s.alpha]);
        });
        return;
    }
    caption(id, offset, [&](const Span& s) {
        const u32 col = x + s.x - offset, top = y + s.y, end = top + s.height;
        u8 level = levels[s.alpha];
        if (col >= tone.overlay && col < tone.overlay + 61 && top < kBoxTop + 41 && end > kBoxTop) {
            if (tone.opacity != 100 || top < kBoxTop || end > kBoxTop + 41) {
                // The run crosses the edge or needs to blend with the returning off box.
                Tone::write(&tone, col, top, 1, s.height, ink.normal[s.alpha]);
                return;
            }
            level = backdrop(level);
        }
        c.fill(c.context, col, top, 1, s.height, level);
    });
}

/// Two 2 px strokes at 45 degrees centered on (x,y), shared by the menu and M4.
inline void cross(const LfoCanvas& c, u32 x, u32 y, u8 level)
{
    // Coverage depends on the distance to the nearer diagonal.
    const u8 ink[] = {level, u8((level * 212 + 128) >> 8), u8((level * 22 + 128) >> 8)};
    for (u32 v = 0; v < 21; ++v) {
        for (u32 u = 0; u < 21; ++u) {
            const u32 a = u < 10 ? 10 - u : u - 10, b = v < 10 ? 10 - v : v - 10;
            const u32 d = a > b ? a - b : b - a;
            if (d > 2 || a + b > 19) {
                continue;
            }
            const u8 shade = a + b == 19 ? u8(ink[1] / 2) : ink[d];
            c.fill(c.context, x - 10 + u, y - 10 + v, 1, 1, shade);
        }
    }
}
enum class Badge { Off, On, Empty, Blocked };

/// A blocked gesture lights only the frame. Keep the X and its backdrop steady.
inline void popup(const LfoCanvas& c, u32 x, u32 y, Badge badge = Badge::Off)
{
    if (badge == Badge::On) {
        // One fill for the middle. The generated runs add the rounded ends and dark caption.
        c.fill(c.context, x + 4, y, 53, 41, kOffWhite);
        for (const auto& s : kOnBadge) {
            c.fill(c.context, x + s.x, y + s.y, 1, s.height, s.alpha);
        }
        return;
    }
    constexpr u32 frameInk = 125; // Stroke level in tools/popup.swift.
    // Each straight edge between the corners is one solid horizontal line.
    const u8 edge = badge == Badge::Blocked ? kOffWhite : frameInk;
    c.fill(c.context, x + 4, y, 53, 1, edge);
    c.fill(c.context, x + 4, y + 40, 53, 1, edge);
    for (const auto& s : kPopupFrame) {
        if (s.x >= 4 && s.x < 57) {
            continue;
        }
        const u8 ink = badge == Badge::Blocked
                           ? u8((s.alpha * kOffWhite + frameInk / 2) / frameInk)
                           : s.alpha;
        c.fill(c.context, x + s.x, y + s.y, 1, s.height, ink);
    }
    if (badge != Badge::Off) {
        cross(c, x + 30, y + 20, kOffWhite);
        return;
    }
    for (const auto& s : kOffCaption) {
        c.fill(c.context, x + s.x, y + s.y, 1, s.height, s.alpha);
    }
}
/// The fixed 14 px encoder dot shares the heading's vertical position.
inline void encoderMark(const LfoCanvas& c, u32 slot, u32 titleY)
{
    const u32 x = slot * 120 + 93, center = titleY + 8;
    // One quadrant from the center out. Coverage is sampled on a 16 by 16 grid.
    constexpr u8 kDisc[7][7] = {
        {255, 255, 255, 255, 255, 255, 217}, {255, 255, 255, 255, 255, 255, 179},
        {255, 255, 255, 255, 255, 255, 101}, {255, 255, 255, 255, 255, 224, 9},
        {255, 255, 255, 255, 245, 57, 0},    {255, 255, 255, 224, 57, 0, 0},
        {217, 179, 101, 9, 0, 0, 0},
    };

    for (u32 i = 0; i < 7; ++i) {
        // One rectangle covers the solid center of both mirrored columns.
        u32 solid = 0;
        while (solid < 7 && kDisc[i][solid] == 255) {
            ++solid;
        }
        if (solid) {
            c.fill(c.context, x + 6 - i, center - solid, 1, 2 * solid, kEncoderShade[slot]);
            c.fill(c.context, x + 7 + i, center - solid, 1, 2 * solid, kEncoderShade[slot]);
        }
        for (u32 j = solid; j < 7; ++j) {
            const u32 coverage = kDisc[i][j];
            if (coverage) {
                const u8 ink = u8((kEncoderShade[slot] * coverage + 127) / 255);
                c.fill(c.context, x + 6 - i, center - 1 - j, 1, 1, ink);
                c.fill(c.context, x + 7 + i, center - 1 - j, 1, 1, ink);
                c.fill(c.context, x + 6 - i, center + j, 1, 1, ink);
                c.fill(c.context, x + 7 + i, center + j, 1, 1, ink);
            }
        }
    }
}

/// @return Column brightness as a percentage, with no cumulative dimming.
constexpr u32 menuGain(bool shift, bool assigned, bool active)
{
    return shift || !assigned ? kDashGain : active ? 100u : 50u;
}
/// Display task only. Track how much of the list is revealed in each column.
inline u8 revealed[4]{};
/// Independent cursor positions, never read by the control callback.
inline CursorMotion cursors[4]{};

/// @return Opacity of the off box in percent. Never skip straight from a
/// revealed list to a solid box if the controller ran ahead of the display.
inline u32 offOpacity(const Frame& bank, u32 slot, bool bypassed)
{
    u32 level = 0;
    if (bypassed && !bank.shift) {
        level = lfoFeedbackLevel(bank, slot);
        constexpr u32 kMaxStep = 17; // One sixth of full strength, rounded up.
        if (revealed[slot] > level + kMaxStep) {
            level = revealed[slot] - kMaxStep;
        }
    }
    revealed[slot] = u8(level);
    return bypassed ? 100 - level : 0;
}

/// @brief Render a 120-pixel column per encoder.
inline void menu(const Frame& bank, const LfoCanvas& c)
{
    c.fill(c.context, 0, 0, 480, kDisplayHeight, 0);
    Tone inactive{c, kDashGain, 0};
    Tone active{c, 100, 0};
    const LfoCanvas dash{&inactive, Tone::write};
    const u32 rows = rowCount(bank);
    // Keep the original header gap when the ninth row needs the two-pixel bottom inset.
    const u32 titleY = rows >= kVisibleRows ? 18 : 20;
    for (u32 i = 0; i < 4; ++i) {
        const u32 left = 7 + i * 120, bit = 1u << i, row = rowFor(bank, i);
        const bool on = row && (bank.enabled & bit);
        const bool empty = !row;
        const u32 off = offOpacity(bank, i, row && !on);
        const u32 opacity = empty || bank.shift ? 100u : off;
        // Never chase through a power change, a cleared slot or the Aux selector.
        if (opacity || bank.aux) {
            cursors[i] = {};
        }
        const u32 selected = cursors[i].advance(row);
        Tone tone{c, menuGain(bank.shift, selected != 0, on),
                  opacity ? boxLeft(i) : 0u, opacity};
        const LfoCanvas shaded{&tone, Tone::write};
        const auto& paper = tone.gain == 100 ? c : shaded;
        if (opacity && opacity < 100) {
            // Start with the box over black. Later list strokes blend against the same mask.
            paper.fill(paper.context, tone.overlay, kBoxTop, 61, 41, 0);
        }
        const bool brightTitle = bank.shift && selected != 0;
        menuLabel(brightTitle ? active : tone, left + 5, titleY, kTitles + i, kSelected[0]);
        encoderMark(selected ? c : dash, i, titleY);
        const auto window = listWindow(rows, selected);
        const u32 inset = bank.aux ? 2 : window.count == kVisibleRows && kInset > 1 ? 1 : kInset;
        u32 offset = 0;
        if constexpr (kScrolling) {
            offset = motion(i).offset(selected, bank.aux ? 0 : captionWidth(selected), bank.shift);
        }
        for (u32 line = 0; line < window.count; ++line) {
            const u32 r = window.first + line;
            const u32 y = window.rowY(line), id = bank.aux && r ? kAux : r,
                      top = y + (r ? inset : 0);
            if (r != selected) {
                menuLabel(r ? tone : inactive, left + 5, top, id, kNames);
            } else {
                if (i) {
                    cursor(paper, left, y, 105, kShade[i]);
                } else {
                    outline(paper, left, y, kShade[i]);
                }
                menuLabel(tone, left + 5, top, id, kSelected[i], offset);
            }
        }
        scrollbar(paper, left + 108, rows, window);
        if (opacity == 100) {
            const auto power = on ? Badge::On : Badge::Off;
            const auto missing = (bank.feedback & bit) ? Badge::Blocked : Badge::Empty;
            popup(c, boxLeft(i), kBoxTop, empty ? missing : power);
        }
    }
}

/// @brief Draw in the editor's right margin, or replace it with the full selector.
inline void draw(const Frame& bank, const LfoCanvas& c)
{
    if (bank.menu) {
        menu(bank, c);
        return;
    }
    for (u32 i = 0; i < 4; ++i) {
        revealed[i] = 0;
        cursors[i] = {};
        if constexpr (kScrolling) {
            motion(i) = {};
        }
    }
    if (!(bank.assigned & (bank.assigned - 1))) {
        return;
    }
    // Mirror the original Four LFOs centers across the display, with the same 30 px pitch.
    constexpr u32 x = kNumberLeft;
    static_assert(kNumberSize < 30, "leave a gap between adjacent page numbers");
    // Let stock typeset the label at the box's left edge on the parameter baseline.
    if (c.caption) {
        c.caption(bank.heading);
    }
    for (u32 i = 0; i < 4; ++i) {
        const u32 y = 66 + i * 30 - kNumberSize / 2;
        const u32 bit = 1u << i;
        if (i == bank.selected && (bank.assigned & bit)) {
            cursor(c, x, y, kNumberSize, kOffWhite, kNumberSize);
            label(c, x, y, kNumbers + i, kDarkInk, kOffWhite);
        } else {
            const u8 ink = (bank.assigned & bank.enabled & bit) ? kOffWhite : 50;
            label(c, x, y, kNumbers + i, ink, 0);
            if (!(bank.assigned & bit)) {
                cross(c, x + kNumberSize / 2, y + kNumberSize / 2, 88);
            }
        }
    }
}
} // namespace lfo_bank
} // namespace extensions
} // namespace opxy
