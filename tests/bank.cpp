// Exercise the exact callbacks installed by the extension.
#include "extension.cpp"

using namespace opxy;
using namespace opxy::extensions;
using namespace opxy::extensions::lfo_bank;
using A = LfoAction;
#define CHECK(x) do { if (!(x)) return (__LINE__ - 1) % 255 + 1; } while (false)

namespace {
u8 image[222][480];
u32 writes;
bool outside;
bool tooBright;
void fill(void*, u32 x, u32 y, u32 w, u32 h, u8 level)
{
    // Check every write, including the antialiased pixels inside reversed digits.
    if (level > 0xcd) tooBright = true;
    if (x >= 480 || y >= 222 || !w || !h || w > 480 - x || h > 222 - y) {
        outside = true;
        return;
    }
    ++writes;
    for (u32 j = y; j < y + h; ++j) {
        for (u32 i = x; i < x + w; ++i) {
            image[j][i] = level;
        }
    }
}
constexpr LfoCanvas canvas{nullptr, fill};
u32 headings;
void heading(u32 x, u32 baseline, const char* text)
{
    if (x == 437 && baseline == 45 && text[0] == 'l' && text[1] == 'f' &&
        text[2] == 'o' && !text[3]) ++headings;
    else outside = true;
}
constexpr LfoEditorCanvas editorCanvas{canvas, heading};

// All four dots are solid. Only clearing a slot dims its dot.
bool matchesCircle(u32 left, u8 ink, u32 titleY)
{
    const u32 center = titleY + 8;
    if (image[center][left + 6] != ink || image[center][left + 1] != ink) return false;
    for (u32 y = titleY; y < titleY + 16; ++y) {
        for (u32 x = left - 15; x <= left + 14; ++x) {
            const u8 pixel = image[y][x];
            if (x < left || x >= left + 14 || y == titleY || y == titleY + 15) {
                if (pixel) return false;
            } else if (pixel > ink || pixel != image[2 * center - 1 - y][x] ||
                       pixel != image[y][left + 13 - (x - left)]) {
                return false;
            }
        }
    }
    return true;
}

// Sample outside the centered overlay so the same check works with every badge.
bool dimmedRow(u32 slot, u32 top, u8 dim)
{
    const u32 left = 7 + slot * 120;
    return image[top + 10][left] == dim &&
           image[top + 10][left + 104] == dim &&
           image[top][left + 15] == dim &&
           image[top + 19][left + 15] == dim &&
           image[top + 10][left + 100] == (slot ? dim : 0);
}

u8 headingPeak(u32 left, u32 titleY)
{
    u8 peak = 0;
    for (u32 y = 0; y < 40; ++y) {
        for (u32 x = left + 5; x < left + 60; ++x) {
            if (image[y][x] && (y < titleY || y >= titleY + 16)) return 0;
            if (image[y][x] > peak) {
                peak = image[y][x];
            }
        }
    }
    return peak;
}
}

int main()
{
    LfoBank bank{};
    bank.visible = true;
    // Every empty/off/on combination, even when all assigned slots are off.
    for (u32 pool = 0; pool < 16; ++pool) {
        for (u32 mask = 0; mask < 16; ++mask) {
            if (mask & ~pool) {
                continue;
            }
            bank.assigned = pool;
            bank.enabled = mask;
            // Shift shows the power state in each column. Release removes only the on badges.
            for (u32 aux = 0; aux < 2; ++aux) {
                auto menu = bank;
                menu.menu = true;
                menu.aux = aux;
                for (i32 held = 1; held >= 0; --held) {
                    menu.shift = held;
                    draw(menu, canvas);
                    for (u32 i = 0; i < 4; ++i) {
                        const u32 bit = 1u << i, center = 120 * i + 60;
                        if (!(pool & bit)) {
                            CHECK(image[90][center] == 125 && image[110][center] == 205); // X
                        } else if (!(mask & bit)) {
                            CHECK(image[90][center] == 125 && image[110][center - 16] == 205); // off
                        } else if (held) {
                            CHECK(image[90][center] == 205 && image[130][center] == 205);
                            CHECK(image[110][center - 14] == 20 && image[110][center + 4] == 20);
                            CHECK(image[110][center] == 205);
                        } else {
                            CHECK(image[90][center] < 205 && image[130][center] < 205);
                        }
                    }
                }
            }
            const bool many = pool && (pool & (pool - 1));
            for (u32 front = 0; front < 4; ++front) {
                bank.selected = front;
                const bool empty = !(pool & (1u << front));
                u32 expected = front;
                if (pool) {
                    do {
                        expected = (expected + 1) % 4;
                    } while (!(pool & (1u << expected)));
                }
                const auto m4 = control(bank, {4, 0, false});
                CHECK(control(bank, {4, 0, true}).action == A::Menu);
                if (many || (pool && empty)) {
                    CHECK(m4.action == A::Show && m4.slot == expected);
                } else {
                    CHECK(m4.action == A::Stock);
                }
                // The stock page is rendered afresh before the editor overlay.
                fill(nullptr, 0, 0, 480, 222, 0);
                writes = 0;
                headings = 0;
                bank.feedback = kLfoEditorCaption;
                draw(bank, editorCanvas);
                bank.feedback = 0;
                CHECK(headings == (many ? 1u : 0u));
                CHECK((writes > 0) == many);
                if (many) {
                    for (u32 y = 0; y < 222; ++y) {
                        for (u32 x = 0; x < 480; ++x) {
                            if (image[y][x]) {
                                CHECK(x >= 437 && x < 463 && y >= 53 && y < 169);
                                CHECK((y - 53) % 30 < 26);
                            }
                        }
                    }
                    for (u32 i = 0; i < 4; ++i) {
                        const u32 x = 437, top = 53 + 30 * i;
                        const bool boxed = i == front && !empty;
                        CHECK(image[top + 13][x] == (boxed ? 205 : 0));
                        CHECK(image[top][x] == (boxed ? 28 : 0));
                        CHECK(image[top + 1][x + 13] == (boxed ? 205 : 0));
                        CHECK(image[top + 24][x + 13] == (boxed ? 205 : 0));
                        if (!boxed) {
                            u32 peak = 0;
                            for (u32 y = top; y < top + 26; ++y) {
                                for (u32 j = x; j < x + 26; ++j) {
                                    if (image[y][j] > peak) peak = image[y][j];
                                }
                            }
                            const u32 bit = 1u << i;
                            CHECK(peak == ((mask & bit) ? 205u : ((pool & bit) ? 50u : 88u)));
                            if (!(pool & bit)) {
                                for (u32 d = 4; d <= 22; ++d) {
                                    CHECK(image[top + d][x + d] == 88);
                                    CHECK(image[top + d][x + 26 - d] == 88);
                                }
                            }
                        } else {
                            // The inverted digit must blend against the same off-white as its box.
                            for (u32 j = kStarts[kNumbers + i]; j < kStarts[kNumbers + i + 1]; ++j) {
                                const auto& s = kInk[j];
                                const u32 a = s.alpha + (s.alpha >> 7);
                                const u32 expectedInk = (20 * a + 205 * (256 - a) + 128) >> 8;
                                CHECK(image[top + s.y][x + s.x] == expectedInk);
                            }
                        }
                    }
                }
                bank.visible = false;
                CHECK(control(bank, {4, 0, false}).action == (pool && empty ? A::Show : A::Stock));
                CHECK(control(bank, {0, 0, true}).action == A::Stock);
                bank.visible = true;
                bank.menu = true;
                CHECK(control(bank, {4, 0, false}).action == (pool && empty ? A::Show : A::Close));
                const bool on = mask & (1u << front);
                for (u32 slot = 0; slot < 4; ++slot) {
                    const bool assigned = pool & (1u << slot);
                    const auto click = control(bank, {slot, 0, false});
                    const auto shiftClick = control(bank, {slot, 0, true});
                    CHECK(click.action == (assigned ? A::Show : A::Stay));
                    CHECK(shiftClick.action == (assigned ? A::Toggle : A::Stay));
                    if (assigned) CHECK(click.slot == slot && shiftClick.slot == slot);
                }
                for (i32 steps = -2; steps <= 2; ++steps) {
                    if (!steps) continue;
                    const auto edit = control(bank, {front, steps, true});
                    if (empty || (steps > 0) == on) {
                        CHECK(edit.action == A::Stay);
                    } else {
                        CHECK(edit.action == A::Toggle && edit.slot == front);
                    }
                }
                bank.menu = false;
                for (u32 knob = 0; knob < 4; ++knob) {
                    CHECK(control(bank, {knob, 0, false}).action == A::Stock);
                    const auto power = control(bank, {knob, 0, true});
                    if (!knob && !empty) {
                        CHECK(power.action == A::Toggle && power.slot == front);
                    } else {
                        CHECK(power.action == A::Stock);
                    }
                    for (i32 steps = -2; steps <= 2; ++steps) {
                        if (!steps) continue;
                        CHECK(control(bank, {knob, steps, false}).action == A::Stock);
                        const auto turn = control(bank, {knob, steps, true});
                        if (knob || empty) {
                            CHECK(turn.action == A::Stock);
                        } else if ((steps > 0) == on) {
                            CHECK(turn.action == A::Stay);
                        } else {
                            CHECK(turn.action == A::Toggle && turn.slot == front);
                        }
                    }
                }
            }
        }
    }
    bank = {};
    bank.visible = true;
    CHECK(control(bank, {4, 0, false}).action == A::Stock);
    bank.menu = true;
    // Even when all four columns are empty the dash is visible and the
    // whole previous editor is gone. Only overflowing lists use the gutter.
    for (auto& line : image) {
        for (auto& pixel : line) {
            pixel = 255;
        }
    }
    draw(bank, canvas);
    const auto emptyView = listWindow(rowCount(bank), 0);
    const u32 titleY = rowCount(bank) >= 9 ? 18 : 20;
    const u32 listTop = emptyView.rowY(0);
    const u32 listEnd = emptyView.rowY(emptyView.count);
    for (u32 y = 0; y < 222; ++y) {
        for (u32 x = 0; x < 480; ++x) {
            const bool bar = rowCount(bank) > kVisibleRows && y >= listTop && y < listEnd &&
                             x % 120 >= 115 && x % 120 < 117;
            if (bar) {
                CHECK(image[y][x]);
            } else if (y < titleY || (y >= titleY + 16 && y < listTop) || y >= listEnd ||
                       x % 120 < 7 || x % 120 >= 112) {
                CHECK(!image[y][x]);
            }
        }
    }
    constexpr u8 bright[] = {205, 75, 150, 205};
    constexpr u8 dots[] = {50, 75, 150, 205};
    constexpr u8 emptyDots[] = {17, 25, 50, 68};
    constexpr u8 half[] = {103, 38, 75, 103};
    constexpr u8 dim[] = {68, 25, 50, 68};
    for (u32 i = 0; i < 4; ++i) {
        const u32 x = i * 120;
        CHECK(dimmedRow(i, listTop, dim[i]));
        CHECK(headingPeak(7 + x, titleY) == 68);
        CHECK(matchesCircle(93 + x, emptyDots[i], titleY));
        for (u32 shift = 0; shift < 2; ++shift) {
            bank.shift = shift;
            bank.feedback = 1u << i;
            draw(bank, canvas);
            // A rejected click lights the same outline with or without Shift.
            constexpr u8 edge = 205;
            CHECK(image[90][x + 60] == edge && image[130][x + 60] == edge);
            CHECK(image[110][x + 30] == edge && image[110][x + 90] == edge);
            CHECK(image[90][(i + 1) % 4 * 120 + 60] == 125);
            CHECK(image[110][x + 60] == 205 && image[105][x + 65] == 205);
            CHECK(matchesCircle(93 + x, emptyDots[i], titleY) && headingPeak(7 + x, titleY) == 68);
            CHECK(dimmedRow(i, listTop, dim[i]));
            bank.feedback = 0;
            draw(bank, canvas);
            CHECK(image[90][x + 60] == 125 && image[130][x + 60] == 125);
            CHECK(image[110][x + 60] == 205);
        }
        bank.shift = false;
    }
    // Cached label colors must round exactly like the original two-stage blend.
    for (u32 style = 0; style < 5; ++style) {
        const auto& palette = style == 4 ? kNames : kSelected[style];
        const u32 fg = style == 4 ? 198 : style < 2 ? 205 : 20;
        const u32 bg = style && style < 4 ? bright[style] : 0;
        for (u32 coverage = 0; coverage < 256; ++coverage) {
            const u32 a = coverage + (coverage >> 7);
            const u32 level = (fg * a + bg * (256 - a) + 128) >> 8;
            CHECK(palette.normal[coverage] == level);
            CHECK(palette.off[coverage] == (level * 50 + 50) / 100);
            CHECK(palette.dim[coverage] == (level * 33 + 50) / 100);
        }
    }
    // Every fixed caption must fit its cell with a five-pixel left inset.
    for (u32 id = 0; id < kTitles + 4; ++id) {
        CHECK(kStarts[id + 1] > kStarts[id]);
        for (u32 j = kStarts[id]; j < kStarts[id + 1]; ++j) {
            const Span& span = kInk[j];
            const bool number = id >= kNumbers && id < kTitles;
            CHECK(span.alpha && span.height && span.y + span.height <= (number ? 26 : 20));
            if (id && id < kAux) {
                CHECK(span.y + span.height + kInset <= kRowHeight);
                if (j > kStarts[id]) CHECK(span.x >= kInk[j - 1].x);
            } else {
                CHECK(span.x < (number ? 26 : 95));
            }
        }
        if (captionWidth(id) > kLabelWidth) {
            // Compare both ends and the midpoint to the original unscrolled ink.
            const u32 travel = captionWidth(id) - kLabelWidth;
            const u32 offsets[] = {0, travel / 2, travel};
            for (u32 offset : offsets) {
                u8 expected[kRowHeight][kLabelWidth]{};
                for (u32 j = kStarts[id]; j < kStarts[id + 1]; ++j) {
                    const auto& s = kInk[j];
                    if (s.x < offset || s.x - offset >= kLabelWidth) continue;
                    const u32 a = s.alpha + (s.alpha >> 7);
                    for (u32 y = s.y; y < s.y + s.height; ++y) {
                        expected[y][s.x - offset] = u8((kOffWhite * a + 128) >> 8);
                    }
                }
                fill(nullptr, 0, 0, 480, kRowHeight, 0);
                label(canvas, 132, 0, id, kOffWhite, 0, offset);
                for (u32 y = 0; y < kRowHeight; ++y) {
                    for (u32 x = 0; x < 480; ++x) {
                        const u8 ink = x >= 132 && x < 132 + kLabelWidth ? expected[y][x - 132] : 0;
                        CHECK(image[y][x] == ink);
                    }
                }
            }
        }
    }
    for (u32 aux = 0; aux < 2; ++aux) {
        bank.aux = aux;
        const u32 headingY = aux ? 20 : titleY;
        for (u32 i = 0; i < 4; ++i) {
            const u32 bit = 1u << i;
            CHECK(control(bank, {i, 0, false}).action == A::Stay);
            CHECK(control(bank, {i, 0, true}).action == A::Stay);
            CHECK(control(bank, {i, -1, false}).action == A::Stay);
            const u32 rows = rowCount(bank);
            // A batch of physical detents has the same destination as separate turns.
            for (i32 from = 0; from < i32(rows); ++from) {
                auto start = bank;
                if (from) {
                    start.assigned |= bit;
                    start.type[i] = kTypes[from - 1];
                }
                for (i32 steps = -i32(rows); steps <= i32(rows); ++steps) {
                    if (!steps) continue;
                    const auto edit = control(start, {i, steps, false});
                    i32 to = from + steps;
                    if (to < 0) to = 0;
                    if (to >= i32(rows)) to = i32(rows) - 1;
                    if (to == from) CHECK(edit.action == A::Stay);
                    else if (!to) CHECK(edit.action == A::Clear && edit.slot == i);
                    else CHECK(edit.action == A::Choose && edit.slot == i && edit.type == kTypes[to - 1]);
                }
                CHECK(control(start, {i, -2147483647 - 1, false}).action == (from ? A::Clear : A::Stay));
                CHECK(control(start, {i, 2147483647, false}).action ==
                      (from == i32(rows) - 1 ? A::Stay : A::Choose));
            }
            for (u32 r = 0; r < rows - 1; ++r) {
                const auto turn = control(bank, {i, 1, false});
                CHECK(turn.action == A::Choose && turn.type == kTypes[r] && turn.slot == i);
                bank.type[i] = turn.type;
                bank.assigned |= bit;
                bank.enabled |= bit;
                const auto toggle = control(bank, {i, 0, true});
                CHECK(toggle.action == A::Toggle && toggle.slot == i);
                const auto open = control(bank, {i, 0, false});
                CHECK(open.action == A::Show && open.slot == i);
                draw(bank, canvas);
                const u32 x = 7 + i * 120;
                const auto view = listWindow(rows, r + 1);
                const u32 y = view.rowY(r + 1 - view.first);
                CHECK(image[view.rowY(0) + 10][x + 108] == 0 || rows > kVisibleRows);
                if (rows >= kVisibleRows && r + 2 == rows) {
                    CHECK(y + 20 == 220);
                    if (rows > kVisibleRows) CHECK(image[219][x + 108] == 205);
                    for (u32 col = x; col < x + 110; ++col) {
                        CHECK(!image[220][col] && !image[221][col]);
                    }
                }
                CHECK(image[y + 10][x] == bright[i] && image[y + 10][x + 104] == bright[i]);
                CHECK(image[y][x] > 0 && image[y][x] < bright[i]);
                CHECK(!image[y - 1][x] && !image[y + 20][x]);
                CHECK(!image[y + 10][x - 1] && !image[y + 10][x + 105]);
                CHECK(!image[view.rowY(0) + 10][x]);
                CHECK(image[y + 10][x + 100] == (i ? bright[i] : 0));
                CHECK(image[y][x + 25] == bright[i]);
                CHECK(image[y + 19][x + 25] == bright[i]);
                CHECK(headingPeak(x, headingY) == 205);
                const u32 left = x + 86;
                CHECK(matchesCircle(left, dots[i], headingY));
                bank.shift = true;
                draw(bank, canvas);
                CHECK(matchesCircle(left, dots[i], headingY) && headingPeak(x, headingY) == 205);
                CHECK(dimmedRow(i, y, dim[i]));
                CHECK(image[90][i * 120 + 60] == 205 && image[110][i * 120 + 46] == 20);
                CHECK(image[headingY + 8][(i + 1) % 4 * 120 + 94] == emptyDots[(i + 1) % 4]);
                bank.shift = false;
                draw(bank, canvas);
                if (bank.aux) {
                    for (u32 j = 90; j < 222; ++j) {
                        for (u32 k = x; k < x + 105; ++k) {
                            CHECK(!image[j][k]);
                        }
                    }
                }
                bank.enabled &= ~bit;
                draw(bank, canvas);
                CHECK(headingPeak(x, headingY) == 103);
                CHECK(dimmedRow(i, y, half[i]));
                CHECK(matchesCircle(left, dots[i], headingY));
                const u32 center = i * 120 + 60;
                CHECK(image[90][center] == 125 && image[130][center] == 125);
                CHECK(image[110][center - 16] == 205);
                u8 covered[41][61], clear[41][61];
                const auto capture = [&](u8 (&pixels)[41][61]) {
                    for (u32 v = 0; v < 41; ++v) {
                        for (u32 u = 0; u < 61; ++u) {
                            pixels[v][u] = image[90 + v][center - 30 + u];
                        }
                    }
                };
                capture(covered);
                bank.feedback = bit;
                draw(bank, canvas);
                CHECK(image[90][center] < 125 && dimmedRow(i, y, half[i]));
                capture(clear);
                // Every pixel, including the list behind the caption, fades between endpoints.
                for (u32 step = 1; step <= 5; ++step) {
                    bank.feedback = bit | (step << (4 + i * 3));
                    draw(bank, canvas);
                    const u32 a = (100 * step + 3) / 6;
                    for (u32 v = 0; v < 41; ++v) {
                        for (u32 u = 0; u < 61; ++u) {
                            const u32 mix = a * covered[v][u] + (100 - a) * clear[v][u];
                            CHECK(image[90 + v][center - 30 + u] == (mix + 50) / 100);
                        }
                    }
                    CHECK(dimmedRow(i, y, half[i]));
                }
                bank.feedback = 0;
                bank.shift = true;
                draw(bank, canvas);
                CHECK(matchesCircle(left, dots[i], headingY) && headingPeak(x, headingY) == 205);
                CHECK(dimmedRow(i, y, dim[i]) && image[90][center] == 125);
                bank.shift = false;
                CHECK(rowFor(bank, i) == r + 1);
            }
            CHECK(control(bank, {i, 1, false}).action == A::Stay);
            for (u32 r = rows - 1; r > 1; --r) {
                const auto turn = control(bank, {i, -1, false});
                CHECK(turn.action == A::Choose && turn.type == kTypes[r-2]);
                bank.type[i] = turn.type;
            }
            CHECK(control(bank, {i, -1, false}).action == A::Clear);
            bank.assigned &= ~bit;
        }
    }
    // If no intermediate timer updates reach the display, the box still
    // takes six separate draws to return. A new turn or Shift takes priority.
    bank = {0, 3, 0, {}, false, true, true, false};
    bank.feedback = 1;
    draw(bank, canvas);
    const u32 hidden = image[90][60];
    u32 previous = hidden;
    bank.feedback = 0;
    for (u32 frame = 1; frame <= 6; ++frame) {
        draw(bank, canvas);
        const u32 current = image[90][60];
        CHECK(current > previous && (current == 125) == (frame == 6));
        CHECK(image[90][180] == 125);
        previous = current;
    }
    bank.feedback = 1;
    draw(bank, canvas);
    bank.feedback = 0;
    draw(bank, canvas);
    CHECK(image[90][60] > hidden && image[90][60] < 125);
    bank.feedback = 1;
    draw(bank, canvas);
    CHECK(image[90][60] == hidden);
    bank.shift = true;
    draw(bank, canvas);
    CHECK(image[90][60] == 125);
    // Between two draws, three detents on knob one and a single step on
    // knob two. Editing and opening use the destination throughout.
    if constexpr (kTypeCount >= 4) {
        bank = {0, 15, 15, {}, false, false, true, false};
        draw(bank, canvas);
        bank.menu = true;
        draw(bank, canvas);
        const auto y = [&](u32 row) { return listWindow(rowCount(bank), row).rowY(row) + 10; };
        bank.type[0] = kTypes[3];
        bank.type[1] = kTypes[1];
        draw(bank, canvas);
        CHECK(image[y(2)][7] == 205 && image[y(4)][7] == 0);
        CHECK(image[y(2)][127] == bright[1]);
        const auto open = control(bank, {0, 0, false});
        CHECK(open.action == A::Show && open.slot == 0 && rowFor(bank, 0) == 4);
        draw(bank, canvas);
        CHECK(image[y(3)][7] == 205 && image[y(2)][127] == bright[1]);
        draw(bank, canvas);
        CHECK(image[y(4)][7] == 205);
        bank.type[0] = kTypes[0];
        draw(bank, canvas);
        CHECK(image[y(3)][7] == 205);
        bank.shift = true;
        draw(bank, canvas);
        CHECK(image[y(1)][7] == dim[0]);
    }
    // M4 follows the last real edit in this menu visit, including bypassed slots.
    bank = {0, 15, 15, {}, false, false, true, false};
    CHECK(control(bank, {4, 0, true}).action == A::Menu);
    bank.menu = true;
    const auto opens = [&](u32 slot) {
        const auto edit = control(bank, {4, 0, false});
        return edit.action == A::Show && edit.slot == slot;
    };
    const auto choose = control(bank, {2, 1, false});
    CHECK(choose.action == A::Choose);
    bank.type[2] = choose.type;
    CHECK(opens(2));
    CHECK(control(bank, {1, 0, true}).action == A::Toggle);
    bank.enabled &= ~2u;
    CHECK(opens(1));
    CHECK(control(bank, {3, 1, true}).action == A::Stay && opens(1));
    CHECK(control(bank, {1, 1, true}).action == A::Toggle);
    bank.enabled |= 2u;
    CHECK(opens(1));
    CHECK(control(bank, {2, -1, true}).action == A::Toggle);
    bank.enabled &= ~4u;
    CHECK(opens(2));
    CHECK(control(bank, {2, -8, false}).action == A::Clear);
    bank.assigned &= ~4u;
    CHECK(control(bank, {2, 0, false}).action == A::Stay && opens(1));
    CHECK(control(bank, {2, 0, true}).action == A::Stay && opens(1));
    CHECK(control(bank, {2, -1, false}).action == A::Stay && opens(1));
    const auto explicitClick = control(bank, {3, 0, false});
    CHECK(explicitClick.action == A::Show && explicitClick.slot == 3);
    bank.menu = false;
    bank.selected = 3;
    CHECK(control(bank, {4, 0, true}).action == A::Menu);
    bank.menu = true;
    CHECK(control(bank, {4, 0, false}).action == A::Close);
    CHECK(!outside && !tooBright);
    return 0;
}
