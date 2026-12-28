#pragma once

#include "FontSettings.h"
#include "GeneralSettings.h"
#include "HotkeySettings.h"
#include "LayoutSettings.h"

#include <cstdint>
#include <string>

namespace probhat_feri::settings {

// Versioned aggregate of all persistent user preferences.
struct UserPreferences {
    static constexpr std::uint32_t kCurrentSchemaVersion = 1u;

    std::uint32_t schemaVersion = kCurrentSchemaVersion;
    GeneralSettings general = GeneralSettings::CreateDefault();
    LayoutSettings layout = LayoutSettings::CreateDefault();
    FontSettings fonts = FontSettings::CreateDefault();
    HotkeySettings hotkeys = HotkeySettings::CreateDefault();

    [[nodiscard]] static UserPreferences CreateDefault();
    [[nodiscard]] Status Validate() const;

    [[nodiscard]] std::string SerializeToJson() const;
    [[nodiscard]] static Status DeserializeFromJson(
        const std::string& jsonText,
        UserPreferences& outPreferences);

    // Returns %APPDATA%\ProbhatFeri\user_preferences.json on Windows,
    // or $XDG_CONFIG_HOME / $HOME/.config/probhat-feri/user_preferences.json elsewhere.
    [[nodiscard]] static std::string GetDefaultFilePath();

    // Atomic UTF-8 save (<path>.tmp -> flush -> replace).
    [[nodiscard]] Status SaveToFile(const std::string& filePath) const;

    // Strict UTF-8 load. Leaves outPreferences unchanged on missing or corrupt file.
    [[nodiscard]] static Status LoadFromFile(
        const std::string& filePath,
        UserPreferences& outPreferences);

    [[nodiscard]] bool operator==(const UserPreferences& other) const noexcept = default;
};

}  // namespace probhat_feri::settings
