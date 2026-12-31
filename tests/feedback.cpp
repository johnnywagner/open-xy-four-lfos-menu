// Exercise the shipped controller-to-display word, including wraparound and rejected edits.
#include "extension.cpp"

using namespace opxy;
using namespace opxy::extensions;
using namespace opxy::extensions::lfo_bank;
#define CHECK(x) do { if (!(x)) return __LINE__; } while (false)

namespace {
u32 now;
u32 micros() { return now; }
Frame tick(const LfoBank& bank, u32 elapsed = 0)
{
    now += elapsed;
    return unpack(bank.track, lfoPage.frame(bank, nullptr, micros));
}
Frame gesture(const LfoBank& bank, const LfoInput& input)
{
    lfoPage.control(bank, input);
    return unpack(bank.track, lfoPage.frame(bank, &input, micros));
}
}

int main()
{
    LfoBank bank{};
    bank.visible = true;
    // Every combination of on, off and empty at every selection, in both encodings.
    for (u32 t = 0; t < 16; ++t) {
        bank.track = t;
        bank.aux = t >= 8;
        for (u32 mode = 0; mode < 3; ++mode) {
            bank.menu = mode > 0;
            bank.shift = mode == 2;
            for (u32 mask = 0; mask < 81; ++mask) {
                bank.assigned = bank.enabled = 0;
                for (u32 i = 0, n = mask; i < 4; ++i, n /= 3) {
                    bank.assigned |= u32(n % 3 != 0) << i;
                    bank.enabled |= u32(n % 3 == 2) << i;
                    bank.type[i] = bank.aux || !(n % 3) ? 0 : (i == 3 ? 6 : i);
                }
                for (u32 slot = 0; slot < 4; ++slot) {
                    bank.selected = slot;
                    const auto word = lfoPage.frame(bank, nullptr, micros);
                    CHECK(word && !(word >> 28));
                    const auto view = unpack(t, word);
                    CHECK(view.selected == slot && view.assigned == bank.assigned);
                    CHECK(view.enabled == bank.enabled && view.aux == bank.aux);
                    CHECK(view.menu == bank.menu && view.shift == bank.shift && !view.feedback);
                    for (u32 i = 0; i < 4; ++i) CHECK(view.type[i] == bank.type[i]);
                }
            }
        }
    }
    bank = {3, 15, 0, {0, 1, 3, 6}, false, true, true, false};
    now = ~0u - 100000;
    for (u32 i = 0; i < 4; ++i) {
        // Already bypassed. A plain turn reveals its list without enabling it.
        gesture(bank, {i, 1, false});
        now += 50000;
    }
    auto view = tick(bank, 250000);
    const u32 levels[] = {17, 33, 50, 67};
    for (u32 i = 0; i < 4; ++i) {
        CHECK(view.type[i] == bank.type[i] && lfoFeedbackLevel(view, i) == levels[i]);
    }
    view = tick(bank, 50000);
    CHECK((view.feedback & 15) == 14 && lfoFeedbackLevel(view, 3) == 50);
    bank.shift = true;
    CHECK(!tick(bank).feedback);
    bank.shift = false;
    CHECK(!tick(bank).feedback);
    gesture(bank, {3, 1, false});
    ++bank.pattern;
    CHECK(!tick(bank).feedback);

    bank.assigned = 0;
    for (u32 slot = 0; slot < 4; ++slot) {
        const u32 bit = 1u << slot;
        now = ~0u - 100000;
        CHECK(!gesture(bank, {slot, -99, false}).feedback);
        CHECK(gesture(bank, {slot, 0, false}).feedback == bit);
        now += 300000;
        CHECK(gesture(bank, {slot, -1, false}).feedback == bit);
        CHECK(tick(bank, 139999).feedback == bit && !tick(bank, 1).feedback);
        CHECK(gesture(bank, {slot, 0, false}).feedback == bit);
        bank.shift = true;
        CHECK(!tick(bank).feedback);
        CHECK(gesture(bank, {slot, -1, true}).feedback == bit);
        CHECK(tick(bank, 300000).feedback == bit);
        CHECK(gesture(bank, {slot, 1, true}).feedback == bit);
        CHECK(tick(bank, 439999).feedback == bit && !tick(bank, 1).feedback);
        bank.shift = false;
    }
    // Only an empty selector opened from another tab requests a front.
    CHECK(control(bank, {4, 0, false}).action == LfoAction::Close);
    bank.menu = false;
    CHECK(control(bank, {4, 0, true}).slot == 4);
    bank.visible = false;
    CHECK(control(bank, {4, 0, true}).slot == 0);
    bank.assigned = 1;
    CHECK(control(bank, {4, 0, true}).slot == 4);

    bank = {0, 3, 1, {0, 1}, false, false, true, false};
    const LfoInput tap{4, 0, false};
    const auto cycle = [&]() {
        auto edit = control(bank, tap);
        bank.selected = edit.slot;
        return unpack(bank.track, frame(bank, &tap, micros)).heading;
    };
    now = ~0u - 500000;
    CHECK(control(bank, tap).action == LfoAction::Show);
    CHECK(tick(bank).heading == 75); // The host refused the swap.
    CHECK(cycle() == 205 && tick(bank, 1000000).heading == 205);
    LfoBank busy{};
    busy.visible = true;
    busy.retained = frame(bank, nullptr, micros);
    const auto fading = tick(busy, 250000);
    CHECK(fading.heading == 140 && fading.selected == bank.selected);
    CHECK(fading.assigned == bank.assigned && fading.enabled == bank.enabled);
    CHECK(tick(bank).heading == 140);
    busy.retained = 0xabcdeff;
    CHECK(frame(busy, nullptr, micros) == busy.retained);
    CHECK(cycle() == 205 && tick(bank, 1250000).heading == 140);
    CHECK(tick(bank, 250000).heading == 75);
    CHECK(cycle() == 205);
    bank.track = 8;
    CHECK(tick(bank).heading == 75);
    CHECK(cycle() == 205);
    CHECK(!frame({}, nullptr, micros) && tick(bank).heading == 75);
    CHECK(cycle() == 205);
    control(bank, {4, 0, true});
    bank.menu = true;
    tick(bank);
    bank.menu = false;
    CHECK(tick(bank).heading == 75);

    bank.menu = true;
    const auto duck = control(bank, {1, 99, false});
    CHECK(duck.action == LfoAction::Choose && !duck.enabled && duck.type == 6);
    CHECK(duck.values[1] == 22937 && duck.values[4] == 32767);
    bank.assigned = 0;
    const auto tremolo = control(bank, {1, 1, false});
    CHECK(tremolo.enabled && !tremolo.type && tremolo.values[0] == 14848);
    return 0;
}
