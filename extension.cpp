/// @file
/// Four independent selectors on the shared M4 editor.
#include <opxy/extension/Extension.hpp>
#include <opxy/extension/LfoPage.hpp>

#include "Draw.hpp"

namespace opxy {
namespace extensions {
namespace lfo_bank {

/// @param mask Low four bits of the bank.
/// @return True for any two or more assigned slots.
constexpr bool multiple(u32 mask)
{
    return (mask & (mask - 1)) != 0;
}

/// @param bank Current slot order.
/// @param mask Nonempty set of selectable slots.
/// @return Next eligible slot after the one in the editor, wrapping once.
constexpr u32 next(const LfoBank& bank, u32 mask)
{
    for (u32 n = 1; n <= 4; ++n) {
        const u32 slot = (bank.selected + n) % 4;
        if (mask & (1u << slot)) {
            return slot;
        }
    }
    return bank.selected;
}

/// Controller only. Remember each edited slot once, newest last. A clear
/// can remove the latest choice without losing the preceding one.
struct MenuEdits {
    u8 order[4] = {};
    u32 count = 0;

    /// @param slot Logical slot 0 through 3 after a type or power change.
    void remember(u32 slot)
    {
        u32 kept = 0;
        for (u32 i = 0; i < count; ++i) {
            if (order[i] != slot) {
                order[kept++] = order[i];
            }
        }
        order[kept] = u8(slot);
        count = kept + 1;
    }
};

/// @param bank Current logical slots.
/// @param input One turn, click or M4 press.
/// @return At most one edit. The SDK retains routing, storage and step locks.
LfoEdit chooseEdit(const LfoBank& bank, const LfoInput& input)
{
    using A = LfoAction;
    static MenuEdits edits{};
    if (input.position == 4) {
        const u32 pool = bank.assigned;
        if (!bank.menu && input.shift) {
            edits.count = 0;
            return {A::Menu, !pool && !bank.visible ? 0u : 4u};
        }
        if (bank.menu) {
            for (u32 i = edits.count; i; --i) {
                const u32 slot = edits.order[i - 1];
                if (pool & (1u << slot)) {
                    return {A::Show, slot};
                }
            }
        }
        // Bypassed pages stay in order. Only an empty page is skipped.
        if (pool && (!(pool & (1u << bank.selected)) ||
                     (!bank.menu && bank.visible && multiple(pool)))) {
            return {A::Show, next(bank, pool)};
        }
        if (bank.menu) {
            return {A::Close};
        }
        // With zero or one slot, stock owns both entry and the ordinary M4 tap.
        return {A::Stock};
    }
    // In the editor the first knob controls whichever slot is displayed.
    if (!bank.menu && (!bank.visible || !input.shift || input.position != 0)) {
        return {A::Stock};
    }
    const u32 slot = bank.menu ? input.position : bank.selected;
    if (slot >= 4) {
        return {A::Stock};
    }
    const u32 bit = 1u << slot;
    const bool assigned = bank.assigned & bit;
    if (!bank.menu && !assigned) {
        return {A::Stock};
    }
    if (input.shift) {
        // A repeated turn in the same direction must not flip the switch again.
        const bool on = bank.enabled & bit;
        if (!assigned || (input.steps && (input.steps > 0) == on)) {
            return {A::Stay};
        }
        if (bank.menu) {
            edits.remember(slot);
        }
        return {A::Toggle, slot};
    }
    if (!input.steps) {
        return assigned ? LfoEdit{A::Show, slot} : LfoEdit{A::Stay};
    }
    // A fast turn can deliver several detents together. Apply only the final
    // row, clamping before addition so even an extreme delta is safe.
    const i32 row = i32(rowFor(bank, slot));
    const i32 last = i32(rowCount(bank)) - 1;
    const i32 target = input.steps <= -row ? 0 : input.steps >= last - row ? last : row + input.steps;
    if (target == row) {
        return {A::Stay};
    }
    if (!target) {
        return {A::Clear, slot};
    }
    edits.remember(slot);
    const u32 type = kTypes[target - 1];
    LfoEdit edit{A::Choose, slot, type, !assigned || bool(bank.enabled & bit)};
    if (!bank.aux) {
        // Factory controls, in instrument ID order with Duck (6) last.
        constexpr u16 kDefaults[][5] = {
            {14848, 16384, 19000, 16384, 0}, {8704, 19000, 2000, 2000, 0},
            {9168, 5024, 2000, 24000, 0}, {19024, 19000, 2000, 0, 0},
            {0, 22937, 16384, 16384, 32767},
        };
        static_assert(kTypeCount == 5 && kTypes[0] == 0 && kTypes[1] == 1 && kTypes[2] == 2 &&
                      kTypes[3] == 3 && kTypes[4] == 6 && kLfoValues == 5, "update factory defaults");
        for (u32 i = 0; i < kLfoValues; ++i) {
            edit.values[i] = kDefaults[target - 1][i];
        }
    }
    return edit;
}

/// Controller-only. The display never reads the timers or menu history.
Feedback feedback{};

/// Interpret a gesture and remember which feedback to start on successful publication.
LfoEdit control(const LfoBank& bank, const LfoInput& input)
{
    const auto edit = chooseEdit(bank, input);
    feedback.request(bank, input, edit);
    return edit;
}

/// Supply the display word from the controller's post-edit snapshot.
u32 frame(const LfoBank& bank, const LfoInput* input, u32 (*micros)())
{
    return feedback.publish(bank, input, micros);
}

/// Run on the display task with the same slot and feedback state from one controller update.
void paint(u32 track, u32 word, const LfoCanvas& canvas)
{
    draw(unpack(track, word), canvas);
}

/// M4 uses the dedicated controller and frame callbacks only.
extern constexpr Hooks hooks{};
/// Install the alternate controls and indicators together.
extern constexpr LfoPage lfoPage{control, frame, paint, kNumberLeft, 45, "lfo"};
} // namespace lfo_bank
} // namespace extensions
} // namespace opxy
