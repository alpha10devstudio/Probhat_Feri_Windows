#pragma once

#include "CommonTypes.h"

#include <string>

namespace probhat_feri::settings {

// Application-level general preferences (no typing-engine logic).
struct GeneralSettings {
    std::string uiLanguage = "bn-BD";          // "bn-BD" or "en-US"
    bool launchOnStartup = false;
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
