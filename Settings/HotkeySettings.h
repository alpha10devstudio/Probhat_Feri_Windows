#pragma once

#include "CommonTypes.h"
#include "HotkeyManager.h"

#include <string>
#include <vector>

namespace probhat_feri::settings {

// Persistent hotkey configuration preserving the approved default shortcuts:
//   PROBHAT FERI: Ctrl + Alt + P
//   BIJOY 52:     Ctrl + Alt + B
//   ENGLISH:      Ctrl + Alt + E
struct HotkeySettings {
    bool allowUserCustomization = true;
    bool preventDuplicateRegistration = true;
    bool reportConflictsWithoutSilentOverride = true;
    bool altGrAware = true;

    HotkeyBinding provatFeri;
    HotkeyBinding bijoy52;
    HotkeyBinding english;

    [[nodiscard]] static HotkeySettings CreateDefault();
    [[nodiscard]] const HotkeyBinding& GetBinding(EngineId id) const noexcept;
    Status SetBinding(const HotkeyBinding& binding);
    Status ResetToDefaults();

    [[nodiscard]] Status Validate() const;
    Status ApplyToHotkeyManager(HotkeyManager& manager) const;
    void CaptureFromHotkeyManager(const HotkeyManager& manager);

    [[nodiscard]] static std::vector<std::string> ModifiersToStrings(ModifierFlags flags);
    [[nodiscard]] static Status StringsToModifiers(
        const std::vector<std::string>& names,
        ModifierFlags& outFlags);
    [[nodiscard]] static std::string VirtualKeyToLabel(std::uint32_t vk);
    [[nodiscard]] static std::uint32_t LabelToVirtualKey(const std::string& label) noexcept;
    [[nodiscard]] static std::string FormatDisplayText(
        ModifierFlags flags,
        std::uint32_t virtualKey);

    [[nodiscard]] bool operator==(const HotkeySettings& other) const noexcept;
};

}  // namespace probhat_feri::settings
