#pragma once

#include "CommonTypes.h"
#include "FontController.h"

#include <string>

namespace probhat_feri::settings {

// Independent per-engine font preference storage.
// Note: These selections configure IME UI previews and preferences; they do not
// override document fonts inside unrelated Windows applications.
struct FontSettings {
    static constexpr const char* kDefaultProvatFeriFont = "Noto Sans Bengali";
    static constexpr const char* kDefaultBijoy52Font = "SutonnyMJ";
    static constexpr const char* kDefaultEnglishFont = "Inter";

    std::string provatFeriFont = kDefaultProvatFeriFont;
    std::string bijoy52Font = kDefaultBijoy52Font;
    std::string englishFont = kDefaultEnglishFont;

    [[nodiscard]] static FontSettings CreateDefault();
    [[nodiscard]] const std::string& GetFontForEngine(EngineId id) const noexcept;
    Status SetFontForEngine(EngineId id, const std::string& familyName);
    Status RestoreDefaultForEngine(EngineId id);

    Status Validate() const;
    Status ApplyToFontManager(fonts::FontController& fontManager) const;
    void CaptureFromFontManager(const fonts::FontController& fontManager);

    [[nodiscard]] bool operator==(const FontSettings& other) const noexcept = default;
};

}  // namespace probhat_feri::settings
