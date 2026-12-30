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

/// @param bank Current logical slots.
/// @param input One turn, click or M4 press.
/// @return At most one edit. The SDK retains routing, storage and step locks.
LfoEdit control(const LfoBank& bank, const LfoInput& input)
{
    using A = LfoAction;
    if (input.position == 4) {
        const u32 pool = bank.assigned;
        if (!bank.menu && input.shift) {
            return {A::Menu};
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
    return target ? LfoEdit{A::Choose, slot, kTypes[target - 1]} : LfoEdit{A::Clear, slot};
}

/// M4 uses the dedicated controller and frame callbacks only.
extern constexpr Hooks hooks{};
/// Install the alternate controls and indicators together.
extern constexpr LfoPage lfoPage{control, draw};
} // namespace lfo_bank
} // namespace extensions
} // namespace opxy
