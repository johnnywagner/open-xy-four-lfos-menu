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
}

int main()
{
    LfoBank bank{};
    bank.visible = true;
    bank.assigned = 15;
    for (u32 mask = 0; mask < 16; ++mask) {
        bank.enabled = mask;
        for (u32 front = 0; front < 4; ++front) {
            bank.selected = front;
            const auto m4 = control(bank, {4, 0, false});
            CHECK(control(bank, {4, 0, true}).action == A::Menu);
            u32 count = 0;
            for (u32 i = 0; i < 4; ++i) {
                count += (mask >> i) & 1;
            }
            if (!count || (count == 1 && (mask & (1u << front)))) {
                CHECK(m4.action == A::Stock);
            } else {
                u32 expected = (front + 1) % 4;
                while (!(mask & (1u << expected))) {
                    expected = (expected + 1) % 4;
                }
                CHECK(m4.action == A::Show && m4.slot == expected);
            }
            writes = 0;
            draw(bank, canvas);
            CHECK((writes > 0) == (count > 1));
            if (count > 1) {
                for (u32 i = 0; i < 4; ++i) {
                    CHECK(image[195][387 + 22 * i] == (i == front ? 255 : 0));
                }
                CHECK(image[193][377 + 22 * front] == 0);
            }
            bank.visible = false;
            CHECK(control(bank, {4, 0, false}).action ==
                  (mask && !(mask & (1u << front)) ? A::Show : A::Stock));
            bank.visible = true;
        }
    }
    bank = {};
    bank.visible = true;
    CHECK(control(bank, {4, 0, false}).action == A::Menu);
    bank.menu = true;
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
                CHECK(image[83 + r * 30][i * 120 + 15] == 255);
                bank.enabled &= ~bit;
                draw(bank, canvas);
                CHECK(image[83 + r * 30][i * 120 + 15] == 108);
                CHECK(rowFor(bank, i) == r + 1);
            }
            CHECK(control(bank, {i, 1, false}).action == A::Stay);
            for (u32 r = aux ? 1 : 5; r > 1; --r) {
                const auto turn = control(bank, {i, -1, true});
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
