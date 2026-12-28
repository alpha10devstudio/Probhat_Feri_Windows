#pragma once

#include "FontController.h"
#include "HotkeyManager.h"
#include "UserPreferences.h"

#include <cstdint>
#include <string>

namespace probhat_feri::settings {

enum class SettingsSection : std::uint8_t {
    All = 0,
    General = 1,
    Layout = 2,
    Fonts = 3,
    Hotkeys = 4
};

// Central coordinator for Phase 09 Settings System.
// Keeps UI responsibilities and engine typing logic strictly separate.
class SettingsController {
public:
    SettingsController() = default;

    [[nodiscard]] const UserPreferences& GetPreferences() const noexcept;
    [[nodiscard]] const GeneralSettings& GetGeneral() const noexcept;
    [[nodiscard]] const LayoutSettings& GetLayout() const noexcept;
    [[nodiscard]] const FontSettings& GetFonts() const noexcept;
    [[nodiscard]] const HotkeySettings& GetHotkeys() const noexcept;

    [[nodiscard]] bool IsDirty() const noexcept;
    void MarkClean() noexcept;

    Status SetGeneral(const GeneralSettings& general);
    Status SetLayout(const LayoutSettings& layout);
    Status SetFonts(const FontSettings& fonts);
    Status SetEngineFont(EngineId engineId, const std::string& familyName);
    Status SetHotkeys(const HotkeySettings& hotkeys);
    Status SetHotkeyBinding(const HotkeyBinding& binding);

    Status ResetSectionToDefaults(SettingsSection section);
    Status ResetAllToDefaults();

    [[nodiscard]] Status Validate() const;

    Status LoadFromFile(const std::string& filePath);
    Status SaveToFile(const std::string& filePath);
    Status LoadDefault();
    Status SaveDefault();

    Status ApplyToRuntime(fonts::FontController& fontManager, HotkeyManager& hotkeyManager) const;
    void CaptureFromRuntime(
        const fonts::FontController& fontManager,
        const HotkeyManager& hotkeyManager);

private:
    UserPreferences preferences_ = UserPreferences::CreateDefault();
    bool dirty_ = false;
};

}  // namespace probhat_feri::settings
