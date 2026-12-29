/// @file
/// Four independent selectors on the shared M4 editor.
#include <opxy/extension/Extension.hpp>
#include <opxy/extension/LfoPage.hpp>

#include "Draw.hpp"

namespace opxy {
namespace extensions {
namespace lfo_bank {

/// @param mask Low four bits of the bank.
/// @return True for any two or more enabled slots.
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
    const u32 slot = input.position;
    if (slot == 4) {
        if (bank.menu) {
            // Leave an empty or bypassed front for a running slot when possible.
            const u32 pool = bank.enabled ? bank.enabled : bank.assigned;
            if (pool && !(pool & (1u << bank.selected))) {
                return {A::Show, next(bank, pool)};
            }
            return {A::Close};
        }
        if (input.shift) {
            return {A::Menu};
        }
        if (bank.enabled && (!(bank.enabled & (1u << bank.selected)) ||
                             (bank.visible && multiple(bank.enabled)))) {
            return {A::Show, next(bank, bank.enabled)};
        }
        if (bank.assigned && !(bank.assigned & (1u << bank.selected))) {
            return {A::Show, next(bank, bank.assigned)};
        }
        // A completely empty bank has no slot for stock to switch back on.
        return {bank.visible && !bank.assigned ? A::Menu : A::Stock};
    }
    if (!bank.menu || slot >= 4) {
        return {A::Stock};
    }
    const bool assigned = bank.assigned & (1u << slot);
    if (!input.steps) {
        if (!assigned) {
            return {A::Stay};
        }
        return {input.shift ? A::Toggle : A::Show, slot};
    }
    const u32 row = rowFor(bank, slot);
    const u32 last = bank.aux ? 1 : 5;
    if (input.steps < 0) {
        if (!row) {
            return {A::Stay};
        }
        return row == 1 ? LfoEdit{A::Clear, slot} : LfoEdit{A::Choose, slot, kTypes[row - 2]};
    }
    return row < last ? LfoEdit{A::Choose, slot, kTypes[row]} : LfoEdit{A::Stay};
}

/// M4 uses the dedicated controller and frame callbacks only.
extern constexpr Hooks hooks{};
/// Install the alternate controls and indicators together.
extern constexpr LfoPage lfoPage{control, draw};
} // namespace lfo_bank
} // namespace extensions
} // namespace opxy
