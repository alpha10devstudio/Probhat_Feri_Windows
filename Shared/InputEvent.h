#pragma once

#include "CommonTypes.h"

#include <cstdint>

namespace probhat_feri {

enum class KeyEventType : std::uint8_t {
    KeyDown = 0,
    KeyUp = 1
};

// Normalized, OS-independent key input event passed from the Windows TSF layer
// through the Main Controller to the single active input engine.
struct InputEvent {
    std::uint32_t virtualKey = 0;       // Windows VK_* code
    std::uint32_t scanCode = 0;         // Hardware scan code
    KeyEventType eventType = KeyEventType::KeyDown;
    ModifierFlags modifiers = ModifierFlags::None;
    bool isExtendedKey = false;
    bool isRepeat = false;
    char16_t unicodeHint = 0;           // Optional translated char from OS layout if available
    std::uint64_t timestampMs = 0;

    [[nodiscard]] constexpr bool IsKeyDown() const noexcept {
        return eventType == KeyEventType::KeyDown;
    }

    [[nodiscard]] constexpr bool IsKeyUp() const noexcept {
        return eventType == KeyEventType::KeyUp;
    }

    [[nodiscard]] constexpr bool IsShiftPressed() const noexcept {
        return HasModifier(modifiers, ModifierFlags::Shift);
    }

    [[nodiscard]] constexpr bool IsCtrlPressed() const noexcept {
        return HasModifier(modifiers, ModifierFlags::Ctrl);
    }

    [[nodiscard]] constexpr bool IsAltPressed() const noexcept {
        return HasModifier(modifiers, ModifierFlags::Alt);
    }

    [[nodiscard]] constexpr bool IsAltGrPressed() const noexcept {
        return HasModifier(modifiers, ModifierFlags::AltGr);
    }

    [[nodiscard]] constexpr bool IsCapsLockOn() const noexcept {
        return HasModifier(modifiers, ModifierFlags::CapsLock);
    }
};

}  // namespace probhat_feri
