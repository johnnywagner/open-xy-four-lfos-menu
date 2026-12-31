/// @file
/// Controller-only gesture timers and the immutable display word.
#pragma once
#include <opxy/extension/LfoPage.hpp>

namespace opxy::extensions::lfo_bank {
constexpr u8 kRest = 75;    ///< Resting stock parameter label.
constexpr u8 kBright = 205; ///< Active parameter label.

/// Display-local copy. The low four feedback bits mark active columns.
struct Frame : LfoBank {
    u32 feedback = 0;
    u8 heading = kRest;
};

/// @param bank Current display snapshot.
/// @param slot Logical slot from 0 to 3.
/// @return Strength of temporary feedback, 0 to 100 percent. Empty-slot warnings stay at full
/// strength. A bypassed turn tapers to zero as the ordinary power indicator returns.
constexpr u32 lfoFeedbackLevel(const Frame& bank, u32 slot)
{
    if (slot >= 4 || !(bank.feedback & (1u << slot))) {
        return 0;
    }
    const u32 step = (bank.feedback >> (4 + 3 * slot)) & 7u;
    constexpr u32 kFadeSteps = 6;
    constexpr u32 kFullPercent = 100;
    return step < kFadeSteps ? kFullPercent - (kFullPercent * step + kFadeSteps / 2) / kFadeSteps
                             : 0;
}

/// Controller-only times. The display receives the current level of each slot together.
struct MenuFeedback {
    u32 active;        ///< Slots with pending feedback, one bit per encoder.
    u32 browsing;      ///< Set for a bypassed turn and clear for a rejected empty-slot gesture.
    u32 pattern;       ///< Pattern owning the pending gestures.
    bool shifted;      ///< Shift mode that owns these timers.
    u32 started[4];    ///< Most recent gesture times in wrapping stock microseconds.

    /// @return Active mask for temporary feedback on this pattern.
    /// @param micros Controller clock, wrapping in microseconds.
    /// @param bank Current controller snapshot after the edit.
    /// @param input Null for a GUI tick, otherwise the just-completed input.
    /// @param steps Zero-initialized return steps per slot, from 0 to 5.
    u32 update(u32 (*micros)(), const LfoBank& bank, const LfoInput* input, u8 (&steps)[4])
    {
        if (!bank.menu || pattern != bank.pattern || shifted != bank.shift ||
            (input && input->position == 4)) {
            active = browsing = 0;
            pattern = bank.pattern;
            shifted = bank.shift;
        }
        if (!bank.menu) {
            return 0;
        }
        // Never convert a type reveal into an empty-slot warning or vice versa.
        const u32 bypassed = bank.assigned & ~bank.enabled;
        active &= (~bank.assigned & ~browsing) | (bypassed & browsing);
        u32 restart = 0;
        if (input && input->position < 4 && input->shift == bank.shift) {
            const u32 bit = 1u << input->position;
            if (input->steps && !bank.shift && (bypassed & bit)) {
                restart = bit;
                browsing |= bit;
            } else if (!(bank.assigned & bit) && (!input->steps || bank.shift)) {
                // Clicks and power gestures are blocked. Plain turns just reach the list boundary.
                restart = bit;
                browsing &= ~bit;
            }
        }
        active |= restart;
        if (active) {
            const u32 now = micros();
            // Unsigned subtraction is safe across the microsecond counter wrap.
            for (u32 i = 0; i < 4; ++i) {
                const u32 bit = 1u << i;
                if (!(active & bit)) {
                    continue;
                }
                if (restart & bit) {
                    started[i] = now;
                }
                const u32 elapsed = now - started[i];
                constexpr u32 kHoldUs = 200000;
                constexpr u32 kStepUs = 50000;
                constexpr u32 kBrowseUs = kHoldUs + 6 * kStepUs;
                if (elapsed >= ((browsing & bit) ? kBrowseUs : 440000u)) {
                    active &= ~bit;
                } else if ((browsing & bit) && elapsed >= kHoldUs) {
                    steps[i] = u8((elapsed - kHoldUs) / kStepUs);
                }
            }
        }
        return active;
    }
};

/// Only a successful cycle within an already visible editor lights the heading.
struct Feedback {
    MenuFeedback menu{};
    u32 owner = 16;
    u32 started = 0;
    u32 intensity = kRest;
    bool cycling = false;
    bool clearing = false;

    /// Record intent on the controller. A refused swap never receives a matching publish.
    void request(const LfoBank& bank, const LfoInput& input, const LfoEdit& edit)
    {
        clearing = edit.action == LfoAction::Clear;
        cycling = input.position == 4 && !input.shift && bank.visible && !bank.menu &&
                  edit.action == LfoAction::Show && edit.slot != bank.selected &&
                  (bank.assigned & (1u << bank.selected));
        if (input.position == 4 && !cycling) {
            owner = 16;
            intensity = kRest;
        }
    }

    /// Hold for one second then fade linearly over half a second, including timer wrap.
    u32 shade(u32 track, bool press, u32 (*micros)())
    {
        if (!press && owner != track) {
            owner = 16;
            return kRest;
        }
        const u32 now = micros();
        if (press) {
            started = now;
            owner = track;
        }
        const u32 elapsed = now - started;
        if (elapsed >= 1500000) {
            owner = 16;
            return kRest;
        }
        return elapsed <= 1000000 ? kBright : kRest + (kBright - kRest) * (1500000 - elapsed) / 500000;
    }

    /// Pack the selected slot and two mode bits followed by four cells. The menu
    /// uses six bits per cell. The editor uses four, leaving eight for the shade.
    /// Low three bits are a type (7 for empty). State 1 is off or an empty
    /// warning. Menu states 2 to 7 reveal an off assignment at six fade levels.
    u32 publish(const LfoBank& bank, const LfoInput* input, u32 (*micros)())
    {
        if (!bank.visible) {
            owner = 16;
            intensity = kRest;
            return 0;
        }
        if (bank.retained) {
            // No fresh rows. Hold the menu exactly as drawn, but keep the editor fade running.
            if (bank.retained & 4) {
                return bank.retained;
            }
            intensity = shade(bank.track, false, micros);
            return (bank.retained & ((1u << 20) - 1)) | (intensity << 20);
        }
        u8 steps[4] = {};
        const u32 active = menu.update(micros, bank, clearing ? nullptr : input, steps);
        const u32 width = bank.menu ? 6 : 4;
        u32 frame = bank.selected | (bank.menu ? 4u | (u32(bank.shift) << 3) : 8u);
        if (!bank.menu) {
            // A Shift-power gesture between GUI ticks keeps the last sampled shade.
            if (!input || cycling) {
                intensity = shade(bank.track, input && cycling, micros);
            }
            frame |= intensity << 20;
        }
        for (u32 i = 0; i < 4; ++i) {
            const u32 bit = 1u << i;
            u32 cell = bank.type[i] & 7u;
            if (!(bank.assigned & bit)) {
                cell = (active & bit) ? 15 : 7;
            } else if (active & bit) {
                cell |= 16 + (u32(steps[i]) << 3);
            } else if (!(bank.enabled & bit)) {
                cell |= 8;
            }
            frame |= cell << (4 + width * i);
        }
        return frame;
    }
};

/// Decode only the word supplied by the host. Never touch controller state here.
constexpr Frame unpack(u32 track, u32 word)
{
    Frame bank{};
    bank.track = track;
    bank.selected = word & 3;
    bank.menu = word & 4;
    bank.shift = bank.menu && (word & 8);
    bank.aux = track >= 8;
    bank.visible = true;
    bank.heading = bank.menu ? kRest : u8(word >> 20);
    const u32 width = bank.menu ? 6 : 4;
    for (u32 i = 0; i < 4; ++i) {
        const u32 bit = 1u << i;
        const u32 cell = (word >> (4 + width * i)) & ((1u << width) - 1);
        const u32 type = cell & 7;
        if (type == 7) {
            if (cell & 8) {
                bank.feedback |= bit;
            }
            continue;
        }
        bank.type[i] = type;
        bank.assigned |= bit;
        if (cell < 8) {
            bank.enabled |= bit;
        } else if (cell >= 16) {
            bank.feedback |= bit | (((cell - 16) >> 3) << (4 + i * 3));
        }
    }
    return bank;
}
} // namespace opxy::extensions::lfo_bank
