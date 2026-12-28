#pragma once

#include "CommonTypes.h"

#include <cstdint>
#include <string>
#include <string_view>

namespace probhat_feri::settings {

// Startup & runtime desktop presentation mode (strictly mutually exclusive).
enum class InterfaceMode : std::uint8_t {
    FloatingBar = 0,  // Default: compact draggable always-on-top Floating Bar on desktop.
    Taskbar = 1       // Minimal: only PROBHAT FERI logo icon in Windows taskbar/notification area.
};

[[nodiscard]] const char* InterfaceModeToKey(InterfaceMode mode) noexcept;
[[nodiscard]] bool ParseInterfaceMode(std::string_view key, InterfaceMode& outMode) noexcept;

// Application-level general preferences (no typing-engine logic).
struct GeneralSettings {
    std::string uiLanguage = "bn-BD";          // "bn-BD" or "en-US"
    bool launchOnStartup = false;              // "Start PROBHAT FERI with Windows"
    InterfaceMode interfaceMode = InterfaceMode::FloatingBar;
    int floatingBarX = -1;                     // -1 = auto default position on work area
    int floatingBarY = -1;                     // -1 = auto default position on work area
    bool showStatusIndicator = true;
    bool showPreviewBar = true;
    bool soundFeedback = false;
    bool commitCompositionOnFocusLoss = true;
    bool commitCompositionOnEngineSwitch = true;

    [[nodiscard]] static GeneralSettings CreateDefault();
    [[nodiscard]] Status Validate() const;
    [[nodiscard]] bool operator==(const GeneralSettings& other) const noexcept = default;
};

}  // namespace probhat_feri::settings
