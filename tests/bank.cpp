// Exercise the exact callbacks installed by the extension.
#include "extension.cpp"

using namespace opxy;
using namespace opxy::extensions;
using namespace opxy::extensions::lfo_bank;
using A = LfoAction;
#define CHECK(x) do { if (!(x)) return __LINE__; } while (false)

namespace {
u8 image[222][480];
u32 writes;
bool outside;
void fill(void*, u32 x, u32 y, u32 w, u32 h, u8 level)
{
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

// All four dots are solid. Only clearing a slot dims its dot.
bool matchesCircle(u32 left, u8 ink)
{
    if (image[27][left + 6] != ink || image[27][left + 1] != ink) return false;
    for (u32 y = 20; y <= 35; ++y) {
        for (u32 x = left - 15; x <= left + 14; ++x) {
            const u8 pixel = image[y][x];
            if (x < left || x >= left + 14 || y == 20 || y == 35) {
                if (pixel) return false;
            } else if (pixel > ink || pixel != image[55 - y][x] ||
                       pixel != image[y][left + 13 - (x - left)]) {
                return false;
            }
        }
    }
    return true;
}

// Sample outside the centered overlay so the same check works with either badge.
bool dimmedRow(u32 slot, u32 top, u8 dim)
{
    const u32 left = 7 + slot * 120;
    return image[top + 10][left] == dim &&
           image[top + 10][left + 104] == dim &&
           image[top][left + 15] == dim &&
           image[top + 19][left + 15] == dim &&
           image[top + 10][left + 100] == (slot ? dim : 0);
}

u8 headingPeak(u32 left)
{
    u8 peak = 0;
    for (u32 y = 20; y < 40; ++y) {
        for (u32 x = left + 5; x < left + 60; ++x) {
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
                writes = 0;
                draw(bank, canvas);
                CHECK((writes > 0) == many);
                if (many) {
                    for (u32 i = 0; i < 4; ++i) {
                        const u32 x = 390 + 22 * i;
                        CHECK(image[205][x] == (i == front ? 255 : 0));
                        CHECK(image[195][x] == (i == front ? 35 : 0));
                        CHECK(!image[194][x] && !image[215][x] && !image[205][x + 20]);
                        CHECK(image[196][x + 10] == (i == front ? 255 : 0));
                        CHECK(image[213][x + 10] == (i == front ? 255 : 0));
                        if (i != front) {
                            u32 peak = 0;
                            for (u32 y = 195; y < 215; ++y) {
                                for (u32 j = x; j < x + 20; ++j) {
                                    if (image[y][j] > peak) peak = image[y][j];
                                }
                            }
                            const u32 bit = 1u << i;
                            CHECK(peak == ((mask & bit) ? 198u : ((pool & bit) ? 110u : 50u)));
                        }
                    }
                }
                bank.visible = false;
                CHECK(control(bank, {4, 0, false}).action == (pool && empty ? A::Show : A::Stock));
                bank.visible = true;
                bank.menu = true;
                CHECK(control(bank, {4, 0, false}).action == (pool && empty ? A::Show : A::Close));
                const bool on = mask & (1u << front);
                CHECK(control(bank, {front, 0, false}).action == (empty ? A::Stay : A::Show));
                CHECK(control(bank, {front, 0, true}).action == (empty ? A::Stay : A::Toggle));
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
    const u32 listTop = emptyView.rowY(0);
    const u32 listEnd = emptyView.rowY(emptyView.count);
    for (u32 y = 0; y < 222; ++y) {
        for (u32 x = 0; x < 480; ++x) {
            const bool bar = rowCount(bank) > kVisibleRows && y >= listTop && y < listEnd &&
                             x % 120 >= 115 && x % 120 < 117;
            if (bar) {
                CHECK(image[y][x]);
            } else if (y < 20 || (y >= 40 && y < listTop) || y >= listEnd ||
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
        CHECK(headingPeak(7 + x) == 68);
        CHECK(matchesCircle(93 + x, emptyDots[i]));
        for (u32 shift = 0; shift < 2; ++shift) {
            bank.shift = shift;
            bank.feedback = 1u << i;
            draw(bank, canvas);
            CHECK(image[90][x + 60] == 125 && image[130][x + 60] == 125);
            CHECK(image[110][x + 60] == 205 && image[105][x + 65] == 205);
            CHECK(matchesCircle(93 + x, emptyDots[i]) && headingPeak(7 + x) == 68);
            CHECK(dimmedRow(i, listTop, dim[i]));
        }
        bank.feedback = 0;
        bank.shift = false;
        draw(bank, canvas);
        CHECK(image[110][x + 60] < 100);
    }
    // Every fixed caption must fit its cell with a five-pixel left inset.
    for (u32 id = 0; id < kTitles + 4; ++id) {
        CHECK(kStarts[id + 1] > kStarts[id]);
        for (u32 j = kStarts[id]; j < kStarts[id + 1]; ++j) {
            const Span& span = kInk[j];
            CHECK(span.alpha && span.height && span.y + span.height <= 20);
            if (id < kAux) CHECK(span.y + span.height <= 19);
            CHECK(span.x < ((id >= kNumbers && id < kTitles) ? 20 : 95));
        }
    }
    for (u32 aux = 0; aux < 2; ++aux) {
        bank.aux = aux;
        for (u32 i = 0; i < 4; ++i) {
            const u32 bit = 1u << i;
            CHECK(control(bank, {i, 0, false}).action == A::Stay);
            CHECK(control(bank, {i, 0, true}).action == A::Stay);
            CHECK(control(bank, {i, -1, false}).action == A::Stay);
            const u32 rows = rowCount(bank);
            for (u32 r = 0; r < rows - 1; ++r) {
                const auto turn = control(bank, {i, 1, false});
                CHECK(turn.action == A::Choose && turn.type == kTypes[r] && turn.slot == i);
                bank.type[i] = turn.type;
                bank.assigned |= bit;
                bank.enabled |= bit;
                const auto press = control(bank, {i, 0, false});
                CHECK(press.action == A::Show && press.slot == i);
                const auto toggle = control(bank, {i, 0, true});
                CHECK(toggle.action == A::Toggle && toggle.slot == i);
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
                CHECK(image[y + 10][x + 95] == (i ? bright[i] : 0));
                CHECK(image[y][x + 25] == bright[i]);
                CHECK(image[y + 19][x + 25] == bright[i]);
                CHECK(headingPeak(x) == 205);
                const u32 left = x + 86;
                CHECK(matchesCircle(left, dots[i]));
                bank.shift = true;
                draw(bank, canvas);
                CHECK(matchesCircle(left, dots[i]) && headingPeak(x) == 205);
                CHECK(dimmedRow(i, y, dim[i]));
                CHECK(image[28][(i + 1) % 4 * 120 + 94] == emptyDots[(i + 1) % 4]);
                bank.shift = false;
                if (bank.aux) {
                    for (u32 j = 90; j < 222; ++j) {
                        for (u32 k = x; k < x + 105; ++k) {
                            CHECK(!image[j][k]);
                        }
                    }
                }
                bank.enabled &= ~bit;
                draw(bank, canvas);
                CHECK(headingPeak(x) == 103);
                CHECK(dimmedRow(i, y, half[i]));
                CHECK(matchesCircle(left, dots[i]));
                const u32 center = i * 120 + 60;
                CHECK(image[90][center] == 125 && image[130][center] == 125);
                CHECK(image[110][center - 16] == 205);
                bank.feedback = bit;
                draw(bank, canvas);
                CHECK(image[90][center] < 125 && dimmedRow(i, y, half[i]));
                bank.feedback = 0;
                bank.shift = true;
                draw(bank, canvas);
                CHECK(matchesCircle(left, dots[i]) && headingPeak(x) == 205);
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
    CHECK(!outside);
    return 0;
}
