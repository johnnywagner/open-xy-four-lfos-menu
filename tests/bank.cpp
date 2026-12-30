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

// Check the solid tab, inset, track and one pixel of clear space around the switch.
bool matchesSwitch(u32 left, u32 tabLeft, u8 track, u8 tab)
{
    for (u32 y = 20; y <= 35; ++y) {
        for (u32 x = left - 1; x <= left + 28; ++x) {
            const bool inside = x >= left && x < left + 28 && y >= 21 && y < 35;
            const bool onTab = x >= tabLeft && x < tabLeft + 10 && y >= 23 && y < 33;
            u8 expected = inside ? track : 0;
            if (onTab) {
                const bool corner = (x == tabLeft || x == tabLeft + 9) && (y == 23 || y == 32);
                expected = corner ? (3 * tab + 5 * track) / 8 : tab;
            } else if ((x == left || x == left + 27) && (y == 21 || y == 34)) {
                expected = 3 * track / 8;
            }
            if (image[y][x] != expected) return false;
        }
    }
    return true;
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
    // whole previous editor is gone. Nothing frames the lists or scrolls.
    for (auto& line : image) {
        for (auto& pixel : line) {
            pixel = 255;
        }
    }
    draw(bank, canvas);
    for (u32 y = 0; y < 222; ++y) {
        for (u32 x = 0; x < 480; ++x) {
            if (y < 20 || (y >= 40 && y < 50) || y >= 170 || x % 120 < 7 || x % 120 >= 112) {
                CHECK(!image[y][x]);
            }
        }
    }
    constexpr u8 bright[] = {205, 75, 150, 205};
    constexpr u8 dim[] = {103, 38, 75, 103};
    for (u32 i = 0; i < 4; ++i) {
        CHECK(image[60][7 + i * 120] == dim[i]);
        CHECK(headingPeak(7 + i * 120) == 103);
        for (u32 y = 21; y < 35; ++y) {
            for (u32 x = 79; x < 107; ++x) {
                CHECK(!image[y][x + i * 120]);
            }
        }
    }
    // Every fixed caption must fit its cell with a five-pixel left inset.
    for (u32 id = 0; id < kTitles + 4; ++id) {
        CHECK(kStarts[id + 1] > kStarts[id]);
        for (u32 j = kStarts[id]; j < kStarts[id + 1]; ++j) {
            const Span& span = kInk[j];
            CHECK(span.alpha && span.height && span.y + span.height <= 20);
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
            for (u32 r = 0; r < (aux ? 1u : 5u); ++r) {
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
                const u32 y = 70 + r * 20;
                CHECK(image[y + 10][x] == bright[i] && image[y + 10][x + 104] == bright[i]);
                CHECK(image[y][x] > 0 && image[y][x] < bright[i]);
                CHECK(!image[y - 1][x] && !image[y + 20][x]);
                CHECK(!image[y + 10][x - 1] && !image[y + 10][x + 105]);
                CHECK(!image[60][x]);
                CHECK(image[y + 10][x + 95] == (i ? bright[i] : 0));
                CHECK(image[y][x + 25] == bright[i]);
                CHECK(image[y + 19][x + 25] == bright[i]);
                CHECK(headingPeak(x) == 205);
                const u32 left = x + 72;
                CHECK(matchesSwitch(left, left + 16, 75, 205));
                bank.shift = true;
                draw(bank, canvas);
                CHECK(matchesSwitch(left, left + 16, 220, 20));
                CHECK(image[28][(i + 1) % 4 * 120 + 79] == 0);
                bank.shift = false;
                if (bank.aux) {
                    for (u32 j = 90; j < 170; ++j) {
                        for (u32 k = x; k < x + 105; ++k) {
                            CHECK(!image[j][k]);
                        }
                    }
                }
                bank.enabled &= ~bit;
                draw(bank, canvas);
                CHECK(headingPeak(x) == 103);
                CHECK(matchesSwitch(left, left + 2, 50, 125));
                bank.shift = true;
                draw(bank, canvas);
                CHECK(matchesSwitch(left, left + 2, 220, 20));
                bank.shift = false;
                CHECK(image[y + 10][x] == dim[i]);
                CHECK(image[y + 10][x + 104] == dim[i]);
                CHECK(image[y + 10][x + 95] == (i ? dim[i] : 0));
                CHECK(rowFor(bank, i) == r + 1);
            }
            CHECK(control(bank, {i, 1, false}).action == A::Stay);
            for (u32 r = aux ? 1 : 5; r > 1; --r) {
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
